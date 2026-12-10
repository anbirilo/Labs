add_test([=[MarkerTest.PrintArrayPrintsAllElements]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.PrintArrayPrintsAllElements]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.PrintArrayPrintsAllElements]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:104]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.MarkersDoNothingBeforeStartSignal]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.MarkersDoNothingBeforeStartSignal]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.MarkersDoNothingBeforeStartSignal]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:112]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.SingleMarkerMarksCellAndThenBlocks]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.SingleMarkerMarksCellAndThenBlocks]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.SingleMarkerMarksCellAndThenBlocks]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:123]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.ArrayContainsOnlyValidMarkerIds]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.ArrayContainsOnlyValidMarkerIds]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.ArrayContainsOnlyValidMarkerIds]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:133]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.TerminatedMarkerClearsOnlyItsOwnCells]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.TerminatedMarkerClearsOnlyItsOwnCells]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.TerminatedMarkerClearsOnlyItsOwnCells]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:150]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.MarkerResumesAfterContinueSignal]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.MarkerResumesAfterContinueSignal]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.MarkerResumesAfterContinueSignal]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:172]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkerTest.TerminatingAllMarkersOneByOneLeavesArrayEmpty]=]  D:/Labs/Os/lab3/build/lab_tests.exe [==[--gtest_filter=MarkerTest.TerminatingAllMarkersOneByOneLeavesArrayEmpty]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkerTest.TerminatingAllMarkersOneByOneLeavesArrayEmpty]=]
  PROPERTIES
    
    DEF_SOURCE_LINE [==[D:\Labs\Os\lab3\tests.cpp:188]==]
    WORKING_DIRECTORY [==[D:/Labs/Os/lab3/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(lab_tests_TESTS [==[MarkerTest.PrintArrayPrintsAllElements]==] [==[MarkerTest.MarkersDoNothingBeforeStartSignal]==] [==[MarkerTest.SingleMarkerMarksCellAndThenBlocks]==] [==[MarkerTest.ArrayContainsOnlyValidMarkerIds]==] [==[MarkerTest.TerminatedMarkerClearsOnlyItsOwnCells]==] [==[MarkerTest.MarkerResumesAfterContinueSignal]==] [==[MarkerTest.TerminatingAllMarkersOneByOneLeavesArrayEmpty]==])
