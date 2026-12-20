extends SceneTree

# Run with the custom console editor --headless --script misc/scripts/test_mq_planet_navigation.gd.
func _initialize() -> void:
	var nav = ClassDB.instantiate("MQPlanetNavigation")
	var center := Vector3(20000000, -4000000, 5000000)
	var origin := center + Vector3(6371000, 0, 0)
	var ground := PackedVector3Array()
	for y in 3:
		for x in 3:
			ground.append(origin + Vector3(0, x, y))

	var ok := OS.has_feature("double") and ClassDB.class_exists("VoxelLodTerrain")
	ok = ok and ClassDB.class_has_method("VoxelInstanceLibrary", "_set_selected_item")
	ok = ok and ClassDB.class_has_method("VoxelGeneratorGraph", "_dummy_function")
	ok = ok and nav != null and origin.x + 0.0625 == (origin + Vector3(0.0625, 0, 0)).x
	if not ok:
		printerr("Missing double precision, navigation or Voxel Tools bindings.")
		quit(1)
		return

	ok = nav.find_path(ground, 3, 0, 8, center, 30.0, 0.25) == PackedInt32Array([0, 4, 8])
	ground[4] = Vector3.INF
	var detour: PackedInt32Array = nav.find_path(ground, 3, 0, 8, center, 30.0, 0.25)
	ok = ok and detour.size() == 5 and not detour.has(4)
	ground[1] = Vector3.INF
	ground[7] = Vector3.INF
	ok = ok and nav.find_path(ground, 3, 0, 8, center, 30.0, 0.25).is_empty()

	var ledge := PackedVector3Array([origin, origin + Vector3(0.4, 1, 0)])
	ok = ok and nav.find_path(ledge, 2, 0, 1, center, 45.0, 0.5).size() == 2
	ok = ok and nav.find_path(ledge, 2, 0, 1, center, 10.0, 0.5).is_empty()
	ok = ok and nav.find_path(ledge, 2, 1, 0, center, 45.0, 0.25).is_empty()
	if ok:
		print("MQ planet navigation passed at Earth radius. Detour: ", detour)
	else:
		printerr("Planet path, blocked sample, slope or step check failed.")
	quit(0 if ok else 1)
