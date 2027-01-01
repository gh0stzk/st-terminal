/* See LICENSE for license details. */
/*
 * Container/remote-host detection, modeled on ptyxis' process leader
 * detection:
 *
 *   1. the basename of /proc/<pid>/exe of the foreground process
 *      (tcgetpgrp) is matched against a table of remote/container tools;
 *   2. otherwise the whole process tree below the shell is scanned:
 *      every descendant's exe name is matched against the same table,
 *      and /proc/<pid>/environ is checked for SSH_CONNECTION, SSH_CLIENT
 *      or SSH_TTY (remote) and the container= environment variable
 *      (container, as set by podman/docker tooling).
 *
 * Remote wins over container when both are present (e.g. ssh into a
 * host and then a container on it). On non-Linux there is no /proc, so
 * detection reports REMOTE_KIND_LOCAL.
 */
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#ifdef __linux__
#include <sys/inotify.h>
#endif

#include "st.h"
#include "win.h"

/* Upper bounds for the /proc scan, the BFS queue and the environ read. */
#define REMOTE_MAXP  4096
#define REMOTE_ENVS  8192

static int rmttyfd = -1;

static const struct {
	const char *exe;
	enum remote_kind kind;
} exec_to_kind[] = {
	{ "ssh",         REMOTE_KIND_REMOTE },
	{ "rlogin",      REMOTE_KIND_REMOTE },
	{ "scp",         REMOTE_KIND_REMOTE },
	{ "sftp",        REMOTE_KIND_REMOTE },
	{ "slogin",      REMOTE_KIND_REMOTE },
	{ "telnet",      REMOTE_KIND_REMOTE },
	{ "mosh",        REMOTE_KIND_REMOTE },
	{ "mosh-client", REMOTE_KIND_REMOTE },
	{ "docker",      REMOTE_KIND_CONTAINER },
	{ "podman",      REMOTE_KIND_CONTAINER },
	{ "toolbox",     REMOTE_KIND_CONTAINER },
	{ "flatpak",     REMOTE_KIND_CONTAINER },
};

void
remote_init(int ttyfd)
{
	rmttyfd = ttyfd;
}

/*
 * inotify watch on /proc: process create/delete events trigger an
 * immediate re-detection instead of waiting for the poll. Returns the
 * fd (add it to the select set) or -1 when inotify is unavailable.
 */
int
remote_watchfd(void)
{
#ifdef __linux__
	static int ino_fd = -1, ino_wd = -1;

	if (ino_fd < 0) {
		ino_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
		if (ino_fd < 0)
			return -1;
		ino_wd = inotify_add_watch(ino_fd, "/proc",
		                              IN_CREATE | IN_DELETE);
		if (ino_wd < 0) {
			close(ino_fd);
			ino_fd = -1;
			return -1;
		}
	}
	return ino_fd;
#else
	return -1;
#endif
}

#ifdef __linux__

static enum remote_kind
exe_kind(pid_t pid)
{
	char path[32], buf[512];
	ssize_t len;
	const char *end;

	snprintf(path, sizeof path, "/proc/%d/exe", (int) pid);
	len = readlink(path, buf, sizeof(buf) - 1);
	if (len <= 0)
		return REMOTE_KIND_UNKNOWN;
	buf[len] = '\0';

	if ((end = strrchr(buf, '/'))) {
		size_t i;
		for (i = 0; i < LEN(exec_to_kind); i++) {
			if (!strcmp(exec_to_kind[i].exe, end + 1))
				return exec_to_kind[i].kind;
		}
	}

	return REMOTE_KIND_UNKNOWN;
}

static enum remote_kind
environ_kind(pid_t pid)
{
	char path[32], buf[REMOTE_ENVS];
	int fd, remote = 0, container = 0;
	ssize_t n, i;

	snprintf(path, sizeof path, "/proc/%d/environ", (int) pid);
	if ((fd = open(path, O_RDONLY)) < 0)
		return REMOTE_KIND_UNKNOWN;

	n = read(fd, buf, sizeof(buf));
	close(fd);
	if (n <= 0)
		return REMOTE_KIND_UNKNOWN;

	/* the last entry may be unterminated; terminate it in place */
	buf[n - 1] = '\0';

	for (i = 0; i < n; ) {
		char *entry = buf + i;
		size_t len = strlen(entry);

		if (len >= 15 && !strncmp(entry, "SSH_CONNECTION=", 15))
			remote = 1;
		else if (len >= 11 && !strncmp(entry, "SSH_CLIENT=", 11))
			remote = 1;
		else if (len >= 8 && !strncmp(entry, "SSH_TTY=", 8))
			remote = 1;
		else if (len >= 10 && !strncmp(entry, "container=", 10))
			container = 1;

		i += len + 1;
	}

	if (remote)
		return REMOTE_KIND_REMOTE;
	if (container)
		return REMOTE_KIND_CONTAINER;
	return REMOTE_KIND_UNKNOWN;
}

static enum remote_kind
scan_tree(void)
{
	static pid_t pids[REMOTE_MAXP], ppid[REMOTE_MAXP];
	static int queue[REMOTE_MAXP];
	static unsigned char seen[REMOTE_MAXP];
	int n = 0, qn = 0, qi = 0;
	int i, j;
	int remote = 0, container = 0;
	DIR *d;
	struct dirent *de;
	pid_t self = getpid();

	if (!(d = opendir("/proc")))
		return REMOTE_KIND_LOCAL;

	while ((de = readdir(d)) != NULL) {
		const char *p;
		char path[512], stat[512];
		FILE *f;
		char *cp;
		char state;
		int val;

		for (p = de->d_name; *p; p++)
			if (!isdigit((unsigned char) *p))
				goto next;

		snprintf(path, sizeof path, "/proc/%s/stat", de->d_name);
		if (!(f = fopen(path, "r")))
			continue;
		if (!fgets(stat, sizeof(stat), f)) {
			fclose(f);
			continue;
		}
		fclose(f);

		/* pid (comm) state ppid ... -- comm may contain parens */
		if (!(cp = strrchr(stat, ')')))
			continue;
		if (sscanf(cp + 1, " %c %d", &state, &val) != 2)
			continue;

		if (n < REMOTE_MAXP) {
			pids[n] = (pid_t) atoi(de->d_name);
			ppid[n] = val;
			n++;
		}
next:		;
	}
	closedir(d);

	/* BFS from every process whose parent is st itself */
	memset(seen, 0, sizeof(seen));
	for (i = 0; i < n; i++) {
		if (ppid[i] == (int) self && !seen[i]) {
			seen[i] = 1;
			queue[qn++] = i;
		}
	}

	while (qi < qn) {
		int idx = queue[qi++];
		enum remote_kind kind;

		kind = exe_kind(pids[idx]);
		if (kind == REMOTE_KIND_CONTAINER)
			container = 1;
		else if (kind == REMOTE_KIND_REMOTE)
			remote = 1;

		kind = environ_kind(pids[idx]);
		if (kind == REMOTE_KIND_CONTAINER)
			container = 1;
		else if (kind == REMOTE_KIND_REMOTE)
			remote = 1;

		for (j = 0; j < n; j++) {
			if (ppid[j] == pids[idx] && !seen[j]) {
				seen[j] = 1;
				queue[qn++] = j;
			}
		}
	}

	if (remote)
		return REMOTE_KIND_REMOTE;
	if (container)
		return REMOTE_KIND_CONTAINER;
	return REMOTE_KIND_LOCAL;
}

int
remote_detect(void)
{
	pid_t fg;
	enum remote_kind kind;

	/* ptyxis-style: check the foreground process leader first */
	fg = tcgetpgrp(rmttyfd);
	if (fg > 0 && (kind = exe_kind(fg)) != REMOTE_KIND_UNKNOWN)
		return kind;

	return scan_tree();
}

#else

int
remote_detect(void)
{
	(void) rmttyfd;
	return REMOTE_KIND_LOCAL;
}

#endif