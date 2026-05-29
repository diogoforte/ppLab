# Unit tests for the game core and the Qt service layer.

qt_add_executable(tst_rules tst_rules.cpp)
target_link_libraries(tst_rules PRIVATE parkout_core Qt6::Test)
add_test(NAME rules COMMAND tst_rules)

qt_add_executable(tst_solver tst_solver.cpp)
target_link_libraries(tst_solver PRIVATE parkout_core Qt6::Test)
add_test(NAME solver COMMAND tst_solver)

qt_add_executable(tst_generator tst_generator.cpp)
target_link_libraries(tst_generator PRIVATE parkout_core Qt6::Test)
add_test(NAME generator COMMAND tst_generator)

qt_add_executable(tst_app tst_app.cpp)
target_link_libraries(tst_app PRIVATE parkout_app Qt6::Test Qt6::Core)
add_test(NAME app COMMAND tst_app)
