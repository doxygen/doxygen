# run all tests sequentially (keep for backward compatibility)
add_custom_target(tests
  COMMENT "Running doxygen tests..."
  COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/runtests.py --doxygen ${PROJECT_BINARY_DIR}/bin/doxygen --inputdir ${PROJECT_SOURCE_DIR}/testing --outputdir ${PROJECT_BINARY_DIR}/testing
  COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/test_search_file_labels.py --doxygen ${PROJECT_BINARY_DIR}/bin/doxygen
  COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/test_images.py --doxygen ${PROJECT_BINARY_DIR}/bin/doxygen
  DEPENDS doxygen ${update_doxmlparser_dependency}
)

# get the files in the testing directory starting with 3 digits and an underscore
file(GLOB TEST_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9][0-9]_*.*")

foreach(TEST_FILE ${TEST_FILES})
  # extract the test name from the file name
  string(REGEX REPLACE "^.*/([0-9][0-9][0-9]*.*)\\.[^.]*$" "\\1" TEST_NAME "${TEST_FILE}")
  # extract the test id from the file name
  string(REGEX REPLACE "^.*/([0-9][0-9][0-9]*).*$" "\\1" TEST_ID "${TEST_FILE}")
  # add a test target for each test
  add_test(NAME ${TEST_NAME}
    COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/runtests.py --id ${TEST_ID} --doxygen $<TARGET_FILE:doxygen> --inputdir ${PROJECT_SOURCE_DIR}/testing --outputdir ${PROJECT_BINARY_DIR}/testing
  )
endforeach()

# the search index is not part of the XML output, so it has its own test script
add_test(NAME search_file_labels
  COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/test_search_file_labels.py --doxygen $<TARGET_FILE:doxygen>
)

# neither are the image files that are copied to the output and the warnings about them
add_test(NAME images
  COMMAND ${Python_EXECUTABLE} ${PROJECT_SOURCE_DIR}/testing/test_images.py --doxygen $<TARGET_FILE:doxygen>
)
