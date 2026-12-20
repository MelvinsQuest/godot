/**************************************************************************/
/*  mq_planet_navigation.cpp                                              */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "mq_planet_navigation.h"

#include "core/math/a_star.h"
#include "core/object/class_db.h"

void MQPlanetNavigation::_bind_methods() {
	ClassDB::bind_method(D_METHOD("find_path", "positions", "width", "start", "goal", "center", "max_slope_degrees", "max_step"), &MQPlanetNavigation::find_path);
}

Vector<int32_t> MQPlanetNavigation::find_path(const Vector<Vector3> &p_positions, int p_width, int p_start, int p_goal, const Vector3 &p_center, real_t p_max_slope_degrees, real_t p_max_step) const {
	if (p_width <= 0 || p_positions.size() > INT32_MAX || p_positions.size() % p_width != 0 ||
			p_start < 0 || p_start >= p_positions.size() || p_goal < 0 || p_goal >= p_positions.size() ||
			!p_center.is_finite() || !Math::is_finite(p_max_slope_degrees) || p_max_slope_degrees < 0 ||
			p_max_slope_degrees > 90 || !Math::is_finite(p_max_step) || p_max_step < 0) {
		return {};
	}

	const int count = p_positions.size();
	const real_t max_grade = Math::sin(Math::deg_to_rad(p_max_slope_degrees));
	Ref<AStar3D> graph;
	graph.instantiate();
	graph->reserve_space(count);
	Vector<real_t> radii;
	radii.resize(count);
	real_t *radius = radii.ptrw();
	for (int i = 0; i < count; i++) {
		const Vector3 local = p_positions[i] - p_center;
		radius[i] = local.length();
		// A non-finite sample marks a blocked or unloaded cell. The center has no up direction.
		if (Math::is_finite(radius[i]) && radius[i] > 0) {
			graph->add_point(i, local);
		}
	}
	if (!graph->has_point(p_start) || !graph->has_point(p_goal)) {
		return {};
	}

	// Radial rise is symmetrical even when the two cells have different up directions.
	auto connect = [&](int p_a, int p_b) {
		if (!graph->has_point(p_a) || !graph->has_point(p_b)) {
			return;
		}
		const real_t rise = Math::abs(radius[p_a] - radius[p_b]);
		const real_t length = p_positions[p_a].distance_to(p_positions[p_b]);
		if (length > 0 && rise <= p_max_step && rise <= length * max_grade) {
			graph->connect_points(p_a, p_b);
		}
	};

	for (int i = 0; i < count; i++) {
		if (i % p_width != 0) {
			connect(i - 1, i);
		}
		if (i >= p_width) {
			connect(i - p_width, i);
		}
	}

	// Both routes around a square must be open before either diagonal is considered.
	for (int i = p_width; i < count; i++) {
		if (i % p_width == 0) {
			continue;
		}
		const int above = i - p_width;
		if (graph->are_points_connected(i, above) && graph->are_points_connected(i, i - 1) &&
				graph->are_points_connected(above - 1, above) && graph->are_points_connected(above - 1, i - 1)) {
			connect(above - 1, i);
			connect(above, i - 1);
		}
	}

	const Vector<int64_t> path = graph->get_id_path(p_start, p_goal);
	Vector<int32_t> result;
	result.resize(path.size());
	for (int i = 0; i < path.size(); i++) {
		result.write[i] = static_cast<int32_t>(path[i]);
	}
	return result;
}
