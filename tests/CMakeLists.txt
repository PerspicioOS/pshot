find_package(Qt6 REQUIRED COMPONENTS Test)

function(pshot_test name)
    qt_add_executable(${name} ${name}.cpp ${ARGN})
    target_link_libraries(${name} PRIVATE pshotcore Qt6::Test Qt6::Gui)
    target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/src)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

pshot_test(tst_annotation)
pshot_test(tst_export)
pshot_test(tst_capture)
# A Session usa o diálogo do sistema (Widgets) só no "Salvar como", que não é testado aqui
pshot_test(tst_session ${PROJECT_SOURCE_DIR}/src/app/session.cpp)
target_link_libraries(tst_session PRIVATE Qt6::Widgets Qt6::Qml)

# Regressão do BUG-001: usa o próprio executável pshot como processo de retenção
pshot_test(tst_clipboard)
target_compile_definitions(tst_clipboard PRIVATE PSHOT_EXE="$<TARGET_FILE:pshot>")
add_dependencies(tst_clipboard pshot)
