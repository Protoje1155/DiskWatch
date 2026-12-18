# Disk Watch

Filesystem activity monitor using fanotify. It logs suspicious high‑entropy writes and abnormal read rates on selected paths.

## How it works

- On close‑after‑write, it samples the file and computes Shannon entropy. If entropy exceeds the threshold, it logs a warning.
- It counts file access events per second for each watched path. If the access rate exceeds the threshold, it logs a warning.

## Fanotify monitoring paths

### Avoid these defaults

❌ `/`
- Extremely noisy
- Package managers, logs, and the kernel create constant churn
- Massive false positives

❌ `/var`
- Log rotation changes entropy constantly
- Package installs cause heavy I/O spikes

❌ `/tmp`
- High churn
- Entropy signals are meaningless

❌ `/etc`
- Low volume, changes are usually legitimate

**Hard block (refuse to start):**
- `/bin`, `/lib`, `/usr`
- `/proc`, `/sys`, `/dev`

### Recommended targets

✅ `/home` (e.g., `/home/a`, `/home/b`)
- User data is the most valuable target

✅ `/mnt` and `/media` (only if present)
- External drives, USB backups, network shares
- Frequently targeted by ransomware

✅ `/srv` (servers only)
- Databases and shared application data
- Skip on non‑server environments

## Testing
### test.sh
Creates test folders under `$HOME/tests` and generates sample files. It supports four modes:

- `./test.sh init`: creates the test folders and sample files.
- `./test.sh read`: performs rapid repeated reads to trigger the read‑rate threshold.
- `./test.sh encrypt`: encrypts files with OpenSSL to trigger high‑entropy detection.
- `./test.sh delete`: removes the test folders and generated files.

