#ifndef UNITY_CONFIG_H
#define UNITY_CONFIG_H

/*************************************************************************************************************
 * Unity configuration of the test binary (UNITY_INCLUDE_CONFIG_H): every character Unity prints goes through
 * the test output forwarder (test_output.h), whose backend the build picks with TEST_OUTPUT.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "test_output.h"

/* ================================================= MACROS ================================================ */
#define UNITY_OUTPUT_START()     TEST_OUTPUT_Start()
#define UNITY_OUTPUT_CHAR(a)     TEST_OUTPUT_Char(a)
#define UNITY_OUTPUT_FLUSH()     TEST_OUTPUT_Flush()
#define UNITY_OUTPUT_COMPLETE()  TEST_OUTPUT_Complete()

#endif /* UNITY_CONFIG_H */
