// 
// 
// TODO: replace this with your own implementation !!!
// 
// This is just a mock
//
//

#ifndef OSAPI_MORTAL_THREAD_H
#define OSAPI_MORTAL_THREAD_H
 
namespace osapi {

class MortalThread : public Thread {
		bool kill_flag = { false };
		
		public:
			virtual void begin();
			virtual void loop();
			virtual void end();
		
			static void threadFunction(void* argument) {
					MortalThread* osapiMortalThreadObject = reinterpret_cast<MortalThread*>(argument);
					if (osapiMortalThreadObject) {
						osapiMortalThreadObject->job();
					}
					
				osThreadExit();
				}
		
		
		MortalThread(int priority, unsigned int stackSize, const char* name = "unnamed")
			: Thread{ priority, stackSize, Joinable::JOINABLE, name } {
				
		}
			
		~MortalThread(){
			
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