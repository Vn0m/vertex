add_executable(glade
    src/main.cpp
    src/PlayerInput.cpp
    src/EnemyAI.cpp
    src/FaceMovement.cpp
    src/Collisions.cpp
    src/CombatSystem.cpp
    src/DebugOverlay.cpp
    src/EnemySpawner.cpp
    src/AttackPose.cpp
    src/Hud.cpp
    src/WorldAudio.cpp
)

target_link_libraries(glade PRIVATE vertex)

if(MSVC)
    target_compile_options(glade PRIVATE /W4)
else()
    target_compile_options(glade PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_compile_definitions(glade PRIVATE
    GLADE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

