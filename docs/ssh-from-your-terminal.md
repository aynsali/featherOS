# Control the laptop from your own Linux terminal (SSH)

This is separate from Feather OS. It works even if Feather is broken or removed.

When you finish, you can type `ssh laptop` on your Arch computer and get a terminal on the antiX laptop, as any user: yourself, your child or root.

How it is kept safe:

- It answers only inside your Tailscale network, never on the home Wi-Fi or the internet.
- It opens only with your key, a file that stays on your Arch computer. No password works, so nobody can guess one.
- The key list on the laptop belongs to root, so your child can't add another key.

**Words used here.** *Laptop* is the child's antiX laptop. *Your computer* is your Arch computer. Replace `YOU` with your own user name on the laptop, `CHILD` with your child's, and `100.x.y.z` with the laptop's Tailscale address.

Keep the laptop beside you until step 5 works. If something goes wrong, you can still log in on it by hand.

---

## Step 1. On your computer: get ready

```
sudo pacman -S --needed openssh tailscale
sudo systemctl enable --now tailscaled
sudo tailscale up
ssh-keygen -t ed25519 -f ~/.ssh/laptop -C "my key for the laptop"
```

- `pacman -S` installs packages. `--needed` skips the ones you already have.
- `systemctl enable --now tailscaled` starts Tailscale. `enable` starts it at every boot, and `--now` starts it right away too.
- `tailscale up` joins your Tailscale network. The first time it prints a link: open it and sign in with the **same account** as the laptop.
- `ssh-keygen` makes your key. `-t ed25519` is the kind of key, `-f` is the file to save it in, and `-C` is a note so you recognise it.

It asks for a **passphrase**. Choose one: then a stolen key file is useless without it.

You now have two files. `~/.ssh/laptop` is the secret key and never leaves your computer. `~/.ssh/laptop.pub` is the public half, which goes to the laptop.

## Step 2. On the laptop: install the SSH server

Log in with your own account, open a terminal and run:

```
sudo apt update
sudo apt install openssh-server
tailscale ip -4
cat /proc/1/comm
```

- `apt update` refreshes the list of packages, and `apt install openssh-server` installs the program that answers SSH.
- `tailscale ip -4` prints the laptop's address, like `100.x.y.z`. `-4` asks for the short kind. Write it down.
- `cat /proc/1/comm` prints the name of the program that starts everything else. It says `runit` or `init`. You need this answer in step 3.

## Step 3. On the laptop: start it now and at every boot

Use **only** the part that matches what step 2 printed.

### If it printed `runit` (the usual one on antiX)

```
ls -d /etc/sv/ssh
```

`ls -d` only checks that the folder is there.

If it prints `/etc/sv/ssh`, go on with the next block. If it says "No such file", first do **Making the service by hand** at the end of this guide, then come back.

```
sudo rm -f /etc/sv/ssh/down /etc/ssh/sshd_not_to_be_run
sudo ln -sfn /etc/sv/ssh /etc/service/ssh
sleep 6
sudo sv status ssh
```

- `rm -f` removes two marker files that would keep SSH off. `-f` means no complaint if they don't exist.
- `ln -sfn` makes a link. `-s` makes it a link and not a copy, `-f` replaces an old one, and `-n` treats an old link as a file, so the new one isn't put inside it. Everything linked in `/etc/service` starts at boot.
- `sleep 6` waits six seconds, because runit looks for new services every five.
- `sv status ssh` must begin with `run: ssh`.

### If it printed `init`

```
sudo rm -f /etc/ssh/sshd_not_to_be_run
sudo update-rc.d ssh defaults
sudo update-rc.d ssh enable
sudo service ssh restart
sudo service ssh status
```

- `update-rc.d ssh defaults` adds SSH to the start-up list, and `enable` switches it on there.
- `service ssh restart` starts it now, and `status` must say that it is running.

## Step 4. Put your key on the laptop

**On your computer**, copy the public half over:

```
scp ~/.ssh/laptop.pub YOU@100.x.y.z:
```

- `scp` copies a file through SSH. The `:` at the end means "into the home folder there", so don't leave it out.
- It asks whether you trust the laptop. Before you type `yes`, compare the fingerprint. **On the laptop**, run `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub`. `-l` shows the fingerprint and `-f` names the file. Both must be the same.
- Then it asks for your password **on the laptop**. This is the only time a password is used.

**On the laptop**, put the key in its place:

```
sudo install -m 644 -o root -g root ~/laptop.pub /etc/ssh/parent_keys
rm ~/laptop.pub
```

- `install` copies a file and sets its rights in one go. `-m 644` lets everyone read it but only the owner change it, and `-o root -g root` makes root the owner.
- `rm` removes the copy you no longer need.

Still on the laptop, write the rules. Copy this whole block at once:

```
sudo tee /etc/ssh/sshd_config.d/10-parent.conf >/dev/null <<'END'
AllowUsers *@100.64.0.0/10 *@fd7a:115c:a1e0::/48
AuthorizedKeysFile /etc/ssh/parent_keys
PasswordAuthentication no
KbdInteractiveAuthentication no
PermitRootLogin prohibit-password
X11Forwarding no
END
sudo sshd -t && echo "The rules are fine"
```

- `tee` writes the lines up to `END` into the file. `>/dev/null` stops it from printing them again.
- `AllowUsers` lets in any user (`*`), but only from Tailscale's addresses.
- `AuthorizedKeysFile` is the one key list for all users. A list in a user's own folder no longer counts.
- The two `no` lines switch passwords off. `prohibit-password` lets root in with the key only.
- `X11Forwarding no` means no windows are sent over SSH. You don't need it for a terminal.
- `sshd -t` only tests the rules. Go on only when it says **The rules are fine**.

Now load them. Use the line for your system:

```
sudo sv restart ssh
```

or, if step 2 printed `init`:

```
sudo service ssh restart
```

## Step 5. On your computer: short names

Open `~/.ssh/config` in an editor, for example with `nano ~/.ssh/config`, and add:

```
Host laptop laptop-child laptop-root
    HostName 100.x.y.z
    IdentityFile ~/.ssh/laptop
    IdentitiesOnly yes
    ServerAliveInterval 30

Host laptop
    User YOU

Host laptop-child
    User CHILD

Host laptop-root
    User root
```

- `HostName` is the laptop's address, and `IdentityFile` is the key to use.
- `IdentitiesOnly yes` offers only that key.
- `ServerAliveInterval 30` sends a small sign of life every 30 seconds, so a quiet terminal doesn't hang.

In `nano`, press Ctrl+O and Enter to save, and Ctrl+X to leave. Then:

```
chmod 600 ~/.ssh/config
ssh laptop
```

- `chmod 600` lets only you read and change the file.
- `ssh laptop` opens the terminal. Type your key's passphrase, and you are in. `exit` leaves.

Try the other two as well: `ssh laptop-child` and `ssh laptop-root`. In each one, `whoami` prints the user you are.

## Step 6. Restart once and try again

```
ssh laptop-root reboot
```

This runs one command, `reboot`, on the laptop and restarts it. Wait until it is back, then `ssh laptop` must work again without anyone touching the laptop. Tailscale has to come up first, so give it a minute.

---

## Using it every day

| You want to | Type on your computer |
|---|---|
| Open a terminal as yourself | `ssh laptop` |
| Open one as your child | `ssh laptop-child` |
| Open one as root | `ssh laptop-root` |
| Run one command | `ssh laptop-root "sv status featherd"` |
| Send a file there | `scp file.tar.gz laptop:Downloads/` |
| Fetch a file | `scp laptop:Downloads/file.txt .` (the `.` means "here") |
| See all users on the laptop | `ssh laptop "getent passwd \| cut -d: -f1"` |
| Type the passphrase only once | `eval "$(ssh-agent)"` and then `ssh-add ~/.ssh/laptop` |

- `getent passwd` lists the accounts, and `cut -d: -f1` keeps the first part of each line, the name. Most of them belong to the system. A new account you make works at once, with the same key.
- `ssh-agent` remembers your key for this terminal, and `ssh-add` gives it the key.

**Be careful as root.** Nothing asks "are you sure", and it can undo Feather's rules. Use `ssh laptop` and `sudo` for most things.

**About Feather.** A terminal you open as your child still follows Feather's rules, so a program may be closed, it may stand still while the laptop is locked, and the time counts as your child's screen time. Your own and root's are not affected by your child's rules.

## If it doesn't work

| What you see | What to do |
|---|---|
| `Connection timed out` | The laptop is off, asleep or offline. On your computer, `tailscale status` shows whether it is there. |
| `Connection refused` | SSH isn't running. On the laptop, do step 3 again. |
| `Permission denied (publickey)` | Wrong key or user name, or you aren't coming through Tailscale. Use the `100.` address, and check `sudo cat /etc/ssh/parent_keys` against `cat ~/.ssh/laptop.pub`. They must be the same. |
| `REMOTE HOST IDENTIFICATION HAS CHANGED` | Normal only if you reinstalled the laptop. Then run `ssh-keygen -R 100.x.y.z` (`-R` forgets the old one) and compare the fingerprint again as in step 4. Otherwise, stop. |
| Asked to open a web page and sign in | Tailscale's own SSH is on and takes the calls. On the laptop: `sudo tailscale set --ssh=false` switches it off. |

To see what SSH says, run `ssh -v laptop`. `-v` prints each step.

## Lost your computer or your key

On the laptop, by hand:

```
sudo rm /etc/ssh/parent_keys
```

Nobody can get in from then on. Remove the lost computer in Tailscale's admin page too. Then make a new key (step 1) and put it in place. Passwords are off now, so carry `laptop.pub` over on a USB stick.

## Switching it all off again

On the laptop with `runit`:

```
sudo sv down ssh
sudo rm /etc/service/ssh
```

With `init`:

```
sudo service ssh stop
sudo update-rc.d ssh disable
```

And to remove the rules and the key list:

```
sudo rm /etc/ssh/sshd_config.d/10-parent.conf /etc/ssh/parent_keys
```

- `sv down` stops the service, and removing the link keeps it off at the next boot. `update-rc.d ssh disable` does the same under `init`.
- Remove the rules only after SSH is off. Without them, passwords work again.

## Making the service by hand (only if step 3 sent you here)

```
sudo mkdir -p /etc/sv/ssh
sudo tee /etc/sv/ssh/run >/dev/null <<'END'
#!/bin/sh
mkdir -p /run/sshd
exec /usr/sbin/sshd -D -e 2>&1
END
sudo chmod 755 /etc/sv/ssh/run
sudo service ssh stop
```

- `mkdir -p` makes the folder, with no complaint if it exists.
- The small file tells runit how to run SSH. `-D` keeps it in the foreground, as runit needs, and `-e` sends its messages to runit.
- `chmod 755` makes the file a program that everyone can run but only root can change.
- `service ssh stop` ends a copy that may already run, because two can't use the same port.

Now go back to step 3.

---

*Tested on 1 January 2027 on a cloud computer with OpenSSH 9.6: the rules, the key for three users (a normal one, a child and root), and that a wrong key, a password, another network and a child's own key list are refused. The hand-made service was also started and restarted by runit there. Not tested on a real antiX laptop, and not the start at boot itself. If a step prints something else, stop there and send me the text.*
