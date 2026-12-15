cmake_minimum_required(VERSION 3.18)

set(SOLUTION_NAME GameOfSarajevo)	#naziv solution-a

#BEGIN common part for all solutions
project(${SOLUTION_NAME})
set(SOURCE_ROOT ${CMAKE_CURRENT_LIST_DIR})
if (WIN32)
	set(HOME_ROOT $ENV{USERPROFILE})
	string(REPLACE "\\" "/" HOME_ROOT "${HOME_ROOT}")
else()
	set(HOME_ROOT $ENV{HOME})
endif()
set(NATID_SDK_ROOT ${HOME_ROOT}/natID.SDK)
include(${NATID_SDK_ROOT}/DevEnv/Common.cmake)
#END common part for all solutions

include(${NATID_SDK_ROOT}/DevEnv/natGUI.cmake)

set(GOS_SRC ${CMAKE_CURRENT_LIST_DIR}/src)

#game logic + AI agents (World, A*/BFS, enemies, Q-learning) - no natID dependency, shared by both programs
file(GLOB GOS_CORE ${GOS_SRC}/core/*.h ${GOS_SRC}/core/*.cpp)

# ------------------------------------------------------------------
# 1) SarajevoTrainer: console program that trains the Q-learning agent and prints the learning curve
# ------------------------------------------------------------------
set(GOS_TRAINER_NAME SarajevoTrainer)
set(GOS_TRAINER_MAIN ${GOS_SRC}/console/main.cpp)
add_executable(${GOS_TRAINER_NAME} ${GOS_TRAINER_MAIN} ${GOS_CORE})
target_include_directories(${GOS_TRAINER_NAME} PRIVATE ${GOS_SRC})
set_target_properties(${GOS_TRAINER_NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
source_group("main" FILES ${GOS_TRAINER_MAIN})
source_group("core" FILES ${GOS_CORE})

# ------------------------------------------------------------------
# 2) GameOfSarajevo: the natID game
# ------------------------------------------------------------------
set(GOS_NAME GameOfSarajevo)
set(GOS_MAIN ${GOS_SRC}/main.cpp)
file(GLOB GOS_APP        ${GOS_SRC}/app/*.h        ${GOS_SRC}/app/*.cpp)
file(GLOB GOS_VIEW       ${GOS_SRC}/view/*.h       ${GOS_SRC}/view/*.cpp)
file(GLOB GOS_CONTROLLER ${GOS_SRC}/controller/*.h ${GOS_SRC}/controller/*.cpp)
file(GLOB GOS_RES_XML    ${CMAKE_CURRENT_LIST_DIR}/res/*.xml ${CMAKE_CURRENT_LIST_DIR}/res/tr/*/*.xml)

#Application icon
set(GOS_PLIST  ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/AppIcon.plist)
if(WIN32)
	set(GOS_WINAPP_ICON ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/winAppIcon.rc)
else()
	set(GOS_WINAPP_ICON ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/winAppIcon.cpp)
endif()

add_executable(${GOS_NAME} ${GOS_MAIN} ${GOS_APP} ${GOS_CORE} ${GOS_VIEW} ${GOS_CONTROLLER}
							${GOS_RES_XML} ${GOS_WINAPP_ICON})

#allows includes like "core/World.h"
target_include_directories(${GOS_NAME} PRIVATE ${GOS_SRC})

source_group("main"           FILES ${GOS_MAIN})
source_group("app"            FILES ${GOS_APP})
source_group("core"           FILES ${GOS_CORE})
source_group("view"           FILES ${GOS_VIEW})
source_group("controller"     FILES ${GOS_CONTROLLER})
source_group("res\\xml"       FILES ${GOS_RES_XML})
source_group("res\\icon"      FILES ${GOS_WINAPP_ICON})

target_link_libraries(${GOS_NAME} debug ${MU_LIB_DEBUG} debug ${NATGUI_LIB_DEBUG}
									optimized ${MU_LIB_RELEASE} optimized ${NATGUI_LIB_RELEASE})

setTargetPropertiesForGUIApp(${GOS_NAME} ${GOS_PLIST})

setAppIcon(${GOS_NAME} ${CMAKE_CURRENT_LIST_DIR})

setIDEPropertiesForGUIExecutable(${GOS_NAME} ${CMAKE_CURRENT_LIST_DIR})

setPlatformDLLPath(${GOS_NAME})

#the game is the startup project; right-click SarajevoTrainer -> Set as Startup Project for the console trainer
set_property(DIRECTORY ${CMAKE_CURRENT_LIST_DIR} PROPERTY VS_STARTUP_PROJECT ${GOS_NAME})
