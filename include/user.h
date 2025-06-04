#ifndef XV6_USER_H
#define XV6_USER_H

#include "types.h" // Ensures size_t is defined if this types.h is used.

struct stat;
struct rtcdate;

// system calls
int fork(void);
int exit(void) __attribute__((noreturn));
int wait(void);		/* POSIX incompatible */
int pipe(int*);
int write(int, const void*, size_t);
int read(int, void*, size_t);
int close(int);
int kill(int);		/* POSIX incompatible */
int exec(char*, char**);	/* POSIX incompatible */
int open(const char*, int);
int mknod(const char*, short, short);
int unlink(const char*);
int fstat(int fd, struct stat*);
int link(const char*, const char*);
int mkdir(const char*);		/* POSIX incompatible */
int chdir(const char*);
int dup(int);
int getpid(void);
char* sbrk(int);
int sleep(int);		/* POSIX incompatible */
int uptime(void);	/* POSIX incompatible */
int chmod(const char *, int);

// ulib.c
int stat(const char*, struct stat*);
char* strcpy(char*, const char*);
void *memmove(void*, const void*, size_t);
char* strchr(const char*, char c);
int strcmp(const char*, const char*);
void printf(int, char*, ...);
char* gets(char*, size_t max);
uint strlen(const char*); // xv6 traditionally uses uint/int for strlen return
void* memset(void*, int, size_t); // Changed to size_t
void* malloc(size_t); // Changed to size_t
void free(void*);
int atoi(const char*);
#endif /* XV6_USER_H */
