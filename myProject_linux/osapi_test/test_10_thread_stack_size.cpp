#include "CUnit/CUnitCI.h"
#include "osapi.h"

static volatile int runFlag = 1;

class TestThread10 : public osapi::Thread
{
public:
    TestThread10() : Thread(2, PTHREAD_STACK_MIN, osapi::JOINABLE) { ; }
private:
    virtual void job() {
        while(runFlag) {
            sleep(5);
        }
    }
};

void TEST_ThreadStackSize(void) {

    printf("Running test 10: thread stack size\n");
    fflush(stdout);

    // create thread
    TestThread10 t;

    // check the initial stack size and usage
    CU_ASSERT(PTHREAD_STACK_MIN == t.getTotalStackSize());
    CU_ASSERT(0 == t.getUsedStackSize());

    // run the thread
    CU_ASSERT(true == t.run());
    // wait a while
    usleep(10000);
    // check thread usage during run
    CU_ASSERT(PTHREAD_STACK_MIN == t.getTotalStackSize());
    CU_ASSERT(0 < t.getUsedStackSize());
    CU_ASSERT(PTHREAD_STACK_MIN > t.getUsedStackSize());

    // make the thread end
    runFlag = 0;
    // wait for the thread to finish
    CU_ASSERT(true == t.join(200));

}
