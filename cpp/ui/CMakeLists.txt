find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets PrintSupport Svg)
# as animações na GPU; sem estes módulos, desenham-se no processador como antes
find_package(Qt6 6.4 QUIET COMPONENTS OpenGL OpenGLWidgets)

# MicroTeX desenha as fórmulas LaTeX (licença MIT). Versão fixa para compilações iguais.
include(FetchContent)
set(QT ON CACHE BOOL "" FORCE)
set(HAVE_LOG OFF CACHE BOOL "" FORCE)
set(GRAPHICS_DEBUG OFF CACHE BOOL "" FORCE)
FetchContent_Declare(microtex
  GIT_REPOSITORY https://github.com/NanoMichael/MicroTeX.git
  GIT_TAG 0e3707f6dafebb121d98b53c64364d16fefe481d
  SOURCE_SUBDIR do-not-add)  # adicionado abaixo, sem os programas de exemplo
FetchContent_MakeAvailable(microtex)
add_subdirectory(${microtex_SOURCE_DIR} ${microtex_BINARY_DIR} EXCLUDE_FROM_ALL)

add_executable(mathlearning
  ../app/main.cpp
  content.cpp
  mathtext.cpp
  copying.cpp
  speaking.cpp details.cpp
  theme.cpp
  sheet.cpp
  bookmarks.cpp
  home.cpp
  graph.cpp
  explore.cpp
  quizview.cpp exampleview.cpp calculatorview.cpp
  toolsview.cpp writing.cpp mathedit.cpp letters.cpp scrolling.cpp
  mainwindow.cpp)
target_include_directories(mathlearning PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(mathlearning PRIVATE mlcore LaTeX Qt6::Widgets Qt6::Svg)
if(Qt6OpenGLWidgets_FOUND AND Qt6OpenGL_FOUND)
  target_sources(mathlearning PRIVATE gputurn.cpp)
  target_link_libraries(mathlearning PRIVATE Qt6::OpenGL Qt6::OpenGLWidgets)
  target_compile_definitions(mathlearning PUBLIC ML_GPU)
endif()
set_target_properties(mathlearning PROPERTIES WIN32_EXECUTABLE ON)

if(WIN32)
  target_sources(mathlearning PRIVATE ${PROJECT_SOURCE_DIR}/app/mathlearning.rc)
endif()

# as texturas do caderno são as mesmas da versão web e vão dentro do programa
set(texturas ${PROJECT_SOURCE_DIR}/../web/texturas)
file(GLOB desenhos ${texturas}/*.png)
qt_add_resources(mathlearning texturas PREFIX /texturas BASE ${texturas} FILES ${desenhos})

# os textos e os tipos de letra das fórmulas: ao lado do programa, ou em Resources no Mac
if(APPLE)
  set(icon ${PROJECT_SOURCE_DIR}/app/MathLearning.icns)
  target_sources(mathlearning PRIVATE ${icon})
  set_source_files_properties(${icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_target_properties(mathlearning PROPERTIES
    MACOSX_BUNDLE ON
    # sem isto, a aplicação instalada não encontra o Qt que o macdeployqt mete lá dentro
    INSTALL_RPATH "@executable_path/../Frameworks"
    OUTPUT_NAME "MathLearning C++"
    MACOSX_BUNDLE_BUNDLE_NAME "MathLearning C++"
    MACOSX_BUNDLE_GUI_IDENTIFIER com.jeanabreu.MathLearning.cpp
    MACOSX_BUNDLE_ICON_FILE MathLearning.icns
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION})
  set(data_dir $<TARGET_BUNDLE_CONTENT_DIR:mathlearning>/Resources)
else()
  set(data_dir $<TARGET_FILE_DIR:mathlearning>)
endif()
# copia-se em todas as compilações, para uma correção num texto ter efeito mesmo sem mudar o código
add_custom_target(mathlearning-data ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/content ${data_dir}/content
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${microtex_SOURCE_DIR}/res ${data_dir}/res
  VERBATIM)
add_dependencies(mathlearning-data mathlearning)

add_test(NAME formulas COMMAND mathlearning --check-formulas)
set_tests_properties(formulas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

install(TARGETS mathlearning BUNDLE DESTINATION . RUNTIME DESTINATION .)
if(MSVC)
  # o runtime do Visual C++ vai ao lado do programa: nem todos os PCs o têm instalado
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
  include(InstallRequiredSystemLibraries)
endif()
if(NOT APPLE)  # no Mac já vão dentro da aplicação
  install(DIRECTORY ${PROJECT_SOURCE_DIR}/content ${microtex_SOURCE_DIR}/res DESTINATION .)
endif()
