// 
// 
// TODO: replace this with your own implementation !!!
// 
// This is just a mock
//
//

#ifndef OSAPI_MORTAL_THREAD_H
#define OSAPI_MORTAL_THREAD_H

#include "osapi.h"
#include "linux/osapi_thread_linux.h"
 
namespace osapi {

class MortalThread : public Thread {
		bool kill_flag = { false };
		
		public:
			virtual void begin() = 0;
			virtual void loop() = 0;
			virtual void end() = 0;
		
			static void threadFunction(void* argument) {
					MortalThread* osapiMortalThreadObject = reinterpret_cast<MortalThread*>(argument);
					if (osapiMortalThreadObject) {
						osapiMortalThreadObject->job();
					}
				}
		
		
		MortalThread(int priority, unsigned int stackSize = PTHREAD_STACK_MIN, const char* name = "unnamed")
			: Thread{ priority, stackSize, Joinable::JOINABLE, name } {
				
		}
			
		~MortalThread() {
			
		}
		
		void kill() {
			this->kill_flag = true;
		}
		
		virtual void job() {
				this->begin();
				
				while( !this->kill_flag ) this->loop();
					
				this->end();
		}
		
	};

} // namespace osapi
 
#endif // OSAPI_MORTAL_THREAD_H