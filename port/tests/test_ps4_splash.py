"""Compile the actual native main loop against host stubs; no PS4 execution claim."""
from pathlib import Path
import subprocess
import tempfile
source = (Path(__file__).resolve().parents[1] / 'engine/ps4/os_ps4.cpp').read_text()
body = source.split('void OS_PS4::run()', 1)[1]
program = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
static std::vector<int> events;
static int remaining, hide_result, hides, errors;
static constexpr uint32_t ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE=0x80000010;
static void print_line(const char*){}
static std::string vformat(const char *text,int){return text;}
#define ERR_PRINT(message) do {(void)(message); ++errors;} while(0)
struct Loop {void initialize(){events.push_back(1);}void finalize(){events.push_back(6);}};
struct Pads {void process(){}};
struct DisplayServer {static DisplayServer *get_singleton(){static DisplayServer display;return &display;}void process_events(){}};
namespace Main {static bool iteration(){events.push_back(2);return --remaining==0;}}
static uint32_t sceSysmoduleLoadModuleInternal(uint32_t id){assert(id==0x80000010);events.push_back(3);return 0;}
static int sceSystemServiceHideSplashScreen(){assert(events.back()==3);events.push_back(4);++hides;return hide_result;}
struct OS_PS4 {Loop *main_loop=nullptr;Pads joypads;void run();};
'''
program += '\nvoid OS_PS4::run()' + body
program += r'''
int main(){
 OS_PS4 os;os.run();assert(events.empty()&&!hides);
 Loop loop;os.main_loop=&loop;remaining=3;os.run();
 assert((events==std::vector<int>{1,2,3,4,2,2,6}) && hides==1 && errors==0);
 events.clear();hides=0;remaining=1;os.run();
 assert((events==std::vector<int>{1,2,6}) && hides==0);
 events.clear();hides=0;remaining=4;hide_result=-1;os.run();
 assert(hides==1 && errors==1 && events.back()==6);
 puts("PASS: actual PS4 main loop loads SystemService and dismisses OS splash once after first running frame; null/early exit and error diagnostics preserved");
}
'''
with tempfile.TemporaryDirectory(prefix='ps4-splash-test-') as temporary:
    root = Path(temporary)
    (root / 'test.cpp').write_text(program)
    subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test')],check=True)
