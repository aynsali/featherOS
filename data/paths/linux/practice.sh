#!/bin/bash
# The practice terminal, as a sandbox: practice.sh FOLDER [bash arguments]. FOLDER becomes /home/student.
# $SHARE holds bin/ (links to the programs named in worlds.json), and passwd and group, one line each:
#   student:x:1000:1000:Student:/home/student:/bin/bash     and     student:x:1000:
# env -i: otherwise /proc/1/environ in the sandbox would show the settings of the session outside.
# No network, own process list, read-only programs, nothing of the child's real files.
share=${SHARE:-/usr/share/feather/practice}
home=$1; shift
exec env -i PATH=/usr/bin:/bin bwrap --unshare-all --die-with-parent --new-session --hostname feather \
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --uid 1000 --gid 1000 --ro-bind "$share/passwd" /etc/passwd --ro-bind "$share/group" /etc/group \
    --ro-bind "$share/bin" /opt/practice/bin --proc /proc --dev /dev --size 33554432 --tmpfs /tmp --size 1048576 --tmpfs /home --bind "$home" /home/student \
    --clearenv --setenv HOME /home/student --setenv USER student --setenv PATH /opt/practice/bin --setenv LC_ALL C.UTF-8 --setenv TZ UTC \
    --setenv GIT_EDITOR true --setenv GIT_MERGE_AUTOEDIT no --setenv GIT_PAGER '' --setenv GIT_TERMINAL_PROMPT 0 --chdir /home/student /bin/bash --noprofile --norc "$@"
