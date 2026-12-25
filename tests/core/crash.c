#include "../../tec.h"

/*
 * A crashing test must be reported as a failure, and the runner must keep
 * going. Previously a single segfault killed the runner and, with stdout
 * piped (as in CI), lost all output.
 *
 * Recovery needs POSIX signals; on other platforms (e.g. Windows) a crash is
 * still reported before the process exits, but the run can't continue, so
 * these tests are compiled out there.
 */
#if TEC_CRASH_RECOVERY

static volatile int crash_progress = 0;

TEC_XFAIL(crash_handling, segfault_is_reported_as_failure) {
    int *volatile null_pointer = NULL;
    TEC_ASSERT(1);
    crash_progress = 1;
    *null_pointer = 42;
    crash_progress = 100; /* never reached */
}

TEC_XFAIL(crash_handling, abort_is_reported_as_failure) {
    crash_progress = 2;
    abort();
}

TEC(crash_handling, runner_survives_crashes) {
    /* Both crashing tests ran and the runner is still alive. */
    TEC_ASSERT_EQ(crash_progress, 2);
}

TEC(crash_handling, assertions_still_work_after_a_crash) {
    TEC_ASSERT_EQ(1 + 1, 2);
    TEC_ASSERT_STR_EQ("ok", "ok");
}

/*
 * The handler must only recover in the runner's own process and thread.
 * Otherwise a crash in a fork()ed child resumes the *whole runner* inside the
 * child, and a crash in a spawned thread longjmps onto the main thread's
 * stack. In both cases the crash must just kill what crashed.
 */
#include <pthread.h>
#include <sys/wait.h>
#include <unistd.h>

static void *crash_thread_main(void *arg) {
    (void)arg;
    abort();
    return NULL;
}

/* Forks, runs `body` in the child with output silenced, and returns the
 * child's wait status. */
static int crash_run_in_child(void (*body)(void)) {
    int status = 0;
    pid_t pid;
    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid == 0) {
        if (freopen("/dev/null", "w", stdout) == NULL ||
            freopen("/dev/null", "w", stderr) == NULL) {
            _exit(98);
        }
        body();
        _exit(99); /* body must not return */
    }
    if (pid < 0 || waitpid(pid, &status, 0) != pid) {
        return -1;
    }
    return status;
}

static void crash_child_aborts(void) { abort(); }

static void crash_child_thread_aborts(void) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, crash_thread_main, NULL) == 0) {
        pthread_join(thread, NULL);
    }
}

TEC(crash_handling, crash_in_forked_child_only_kills_the_child) {
    int status = crash_run_in_child(crash_child_aborts);
    TEC_ASSERT_NE(status, -1);
    TEC_ASSERT_TRUE(WIFSIGNALED(status));
    TEC_ASSERT_EQ(WTERMSIG(status), SIGABRT);
}

TEC(crash_handling, crash_in_other_thread_is_not_recovered) {
    int status = crash_run_in_child(crash_child_thread_aborts);
    TEC_ASSERT_NE(status, -1);
    TEC_ASSERT_TRUE(WIFSIGNALED(status));
    TEC_ASSERT_EQ(WTERMSIG(status), SIGABRT);
}

#endif
