add_library(relay-world STATIC
    src/airport/air_traffic.cpp
    src/airport/races.cpp
    src/city/airport.cpp
    src/city/beltway_access.cpp
    src/city/destination_sites.cpp
    src/city/districts.cpp
    src/city/ground.cpp
    src/city/intersections.cpp
    src/city/layout_math.cpp
    src/city/road_markings.cpp
    src/city/road_rules.cpp
    src/city/river.cpp
    src/city/services.cpp
    src/city/street_geometry.cpp
    src/city/street_network.cpp
    src/city_layout.cpp
    src/geometry.cpp
    src/highway.cpp
    src/highway/barriers.cpp
    src/highway/bridge_supports.cpp
    src/highway/grading.cpp
    src/highway/guidance.cpp
    src/highway/races.cpp
    src/navigation.cpp
    src/navigation/road_routes.cpp
    src/open_world.cpp
    src/railway.cpp
    src/roadside_audio.cpp
    src/scenery.cpp
    src/scenery/advertising.cpp
    src/scenery/airport.cpp
    src/scenery/airport_aircraft.cpp
    src/scenery/airport_businesses.cpp
    src/scenery/airport_landmarks.cpp
    src/scenery/airport_parking.cpp
    src/scenery/airport_runways.cpp
    src/scenery/airport_terminals.cpp
    src/scenery/airport_wayfinding.cpp
    src/scenery/architecture_materials.cpp
    src/scenery/art.cpp
    src/scenery/bridge_structure.cpp
    src/scenery/building_design.cpp
    src/scenery/building_facades.cpp
    src/scenery/complex_frontages.cpp
    src/scenery/building_silhouettes.cpp
    src/scenery/circuit_facilities.cpp
    src/scenery/city_blocks.cpp
    src/scenery/city_destinations.cpp
    src/scenery/city_monuments.cpp
    src/scenery/coastal_landscape.cpp
    src/scenery/destination_parking.cpp
    src/scenery/country_vegetation.cpp
    src/scenery/dealerships.cpp
    src/scenery/direction_signs.cpp
    src/scenery/entries.cpp
    src/scenery/fuel_station.cpp
    src/scenery/garage_workshop.cpp
    src/scenery/highway.cpp
    src/scenery/highway_panel.cpp
    src/scenery/highway_signs.cpp
    src/scenery/industrial.cpp
    src/scenery/junction_lighting.cpp
    src/scenery/junctions.cpp
    src/scenery/landmarks.cpp
    src/scenery/market_furniture.cpp
    src/scenery/material_upload.cpp
    src/scenery/metro.cpp
    src/scenery/metro_materials.cpp
    src/scenery/metro_stations.cpp
    src/scenery/metro_vehicles.cpp
    src/scenery/monument_lights.cpp
    src/scenery/night_irradiance.cpp
    src/scenery/neighborhood_models.cpp
    src/scenery/outer_landmarks.cpp
    src/scenery/palisade_row.cpp
    src/scenery/parcel_access.cpp
    src/scenery/props.cpp
    src/scenery/recreation_parks.cpp
    src/scenery/residential_yards.cpp
    src/scenery/road_signs.cpp
    src/scenery/district_signs.cpp
    src/scenery/paving_material.cpp
    src/scenery/road_surface.cpp
    src/scenery/safehouse.cpp
    src/scenery/showcase.cpp
    src/scenery/sign_atlas.cpp
    src/scenery/storefronts.cpp
    src/scenery/street_furniture.cpp
    src/scenery/street_markings.cpp
    src/scenery/street_materials.cpp
    src/scenery/street_props.cpp
    src/scenery/stadium.cpp
    src/scenery/streets.cpp
    src/scenery/studio_lighting.cpp
    src/scenery/terrain.cpp
    src/scenery/tower_roofs.cpp
    src/scenery/vegetation.cpp
    src/scenery/waterfront.cpp
    src/scenery/waterways.cpp
    src/scenery/windows.cpp
    src/scenery/workshop_exterior.cpp
    src/scenery/workshop_frontage.cpp
    src/scenery/workshop_interior_equipment.cpp
    src/scenery/workshop_interiors.cpp
    src/scenery/workshop_advertising.cpp
    src/scenery/workshop_lighting.cpp
    src/scenery/workshop_rooms.cpp
    src/scenery/world_lettering.cpp
    src/surface_maps.cpp
    src/track.cpp
    src/world_weather.cpp)
target_include_directories(relay-world PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(relay-world PUBLIC JSD::GameEngineStatic)


relay_warnings(relay-world)

# Glassport is generated from code and compiled survey data. Invalidate the
# baked terrain even on local edits that don't change the release version.
file(GLOB_RECURSE terrain_inputs CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.inc" "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${RACE_ENGINE}/include/frontier/*.hpp" "${RACE_ENGINE}/src/mesh_tools.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${terrain_inputs})
set(terrain_identity "${CMAKE_SYSTEM_NAME}|${CMAKE_SYSTEM_PROCESSOR}|${CMAKE_CXX_COMPILER_ID}|${CMAKE_CXX_COMPILER_VERSION}|${CMAKE_CXX_FLAGS}|${CMAKE_CXX_FLAGS_RELEASE}|${CMAKE_CXX_FLAGS_DEBUG}|${APEX_RELAY_ENGINE_VERSION}")
foreach(input IN LISTS terrain_inputs)
    file(SHA256 "${input}" digest)
    string(APPEND terrain_identity "|${digest}")
endforeach()
string(SHA256 terrain_digest "${terrain_identity}")
set_property(SOURCE src/scenery/terrain.cpp APPEND PROPERTY COMPILE_DEFINITIONS
    "RELAY_TERRAIN_BUILD=\"${terrain_digest}-$<CONFIG>\"")
