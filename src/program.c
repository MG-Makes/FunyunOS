#define _GNU_SOURCE /* POSIX_SPAWN_USEVFORK */
#include "program.h"

#ifndef __EMSCRIPTEN__
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
extern char **environ;

pid_t program_start(const char *path, char *const args[], const char *out, const char *err)
{
    /* Onion's sound helper is loaded into us; others must not get it. */
    int n = 0;
    while (environ[n]) n++;
    char **env = calloc((size_t)n + 1, sizeof *env);
    if (!env) return 0;
    for (int i = 0, k = 0; i < n; i++)
        if (strncmp(environ[i], "LD_PRELOAD=", 11)) env[k++] = environ[i];
    /* nor the screen and sound we have open */
    for (int fd = 3; fd < 64; fd++) {
        int flags = fcntl(fd, F_GETFD);
        if (flags >= 0) fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    }
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&files, 1, out, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawn_file_actions_addopen(&files, 2, err, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    short flags = POSIX_SPAWN_SETPGROUP;
#ifdef POSIX_SPAWN_USEVFORK /* don't copy our memory: that would slow a frame */
    flags |= POSIX_SPAWN_USEVFORK;
#endif
    posix_spawnattr_setflags(&attr, flags);
    posix_spawnattr_setpgroup(&attr, 0);
    pid_t pid = 0;
    if (posix_spawn(&pid, path, &files, &attr, args, env)) pid = 0;
    posix_spawn_file_actions_destroy(&files);
    posix_spawnattr_destroy(&attr);
    free(env);
    return pid;
}
#else
typedef int nothing_here;
#endif
