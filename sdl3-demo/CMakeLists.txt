find_package(SDL3 REQUIRED)
find_package(SDL3_mixer REQUIRED)
find_package(glm REQUIRED)
find_package(tinyxml2 REQUIRED)

add_executable (sdl3-demo
	"sdl3-demo.cpp"
	"timer.h"
	"animation.h"
	"tmx.h"
	"tmx.cpp"
	"gameworld.h"
	"components/component.h"
	"components/animationcomponent.h"
	"components/spritecomponent.h"
	"components/spritecomponent.cpp"
	"components/cameracomponent.h"
	"components/inputcomponent.h"
	"components/inputcomponent.cpp"
	"components/inputevent.h"
	"gameevent.h"
	"gamestate.h"
	"sdlstate.h"
	"ext/stb/stb_image.h" "components/inputcomponent.h" "framestage.h" "components/inputevent.h" "gameevents.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET sdl3-demo PROPERTY CXX_STANDARD 26)
endif()

target_link_libraries(sdl3-demo PRIVATE SDL3::SDL3 SDL3_mixer::SDL3_mixer glm::glm tinyxml2::tinyxml2)
target_include_directories(sdl3-demo PRIVATE "ext/")
