// objective: test #endif and #else on the line after extern "C" without a brace, see issue #11675
// config: EXTRACT_ALL=YES
// check: 175__extern__c__directive_8h.xml

#ifndef _DEBUG
extern "C"
#endif
void init();

#ifndef _DEBUG
extern "C"
#else
void debugInit();
#endif
void shutdown();
