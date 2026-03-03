#ifndef FIRMWARE_VERSION_H_
#define FIRMWARE_VERSION_H_

#define MAJOR            1
#define MINOR            1
#define PATCH            3
#define STRINGIZE2(s)    #s
#define STRINGIZE(s)     STRINGIZE2(s)
#define FIRMWARE_VERSION "   BETA " \
                         "V" STRINGIZE(MAJOR) "." STRINGIZE(MINOR) "." STRINGIZE(PATCH)
// #define FIRMWARE_VERSION "v" STRINGIZE(MAJOR) "." STRINGIZE(MINOR) "." STRINGIZE(PATCH)

#endif /* FIRMWARE_VERSION_H_ */