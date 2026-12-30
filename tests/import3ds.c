/* Host smoke test in a disposable directory containing models.csv and 3ds/PocketV3/. */
#include "../3ds/rom_import.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <fcntl.h>
#endif
static int budget;
static int progress(const ImportStats *s){(void)s;return --budget!=0;}
int main(int argc,char **argv){
#ifdef _WIN32
 _set_fmode(_O_BINARY);
#endif
 ImportStats s;
 budget=argc>2?atoi(argv[2]):0;
 int first=import_roms(argc>1&&atoi(argv[1]),&s,progress);
 printf("%d %d %d %d %d %d %d %d\n",first,s.checked,s.added,s.known,s.unknown,s.conflict,s.errors,s.stopped);
 return 0;
}
