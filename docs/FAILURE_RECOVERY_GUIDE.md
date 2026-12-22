# Local recording recovery

Use disposable fixtures for tests. Preserve the original source, recording directory and application data. Only one application instance should write to a dedicated local recording directory. An unclean exit can leave any of the following artifacts.

| Observation | Meaning | Safe response |
| --- | --- | --- |
| Checking or Armed | No frame committed yet | Stop cancels admission. Wait for settlement. |
| Finalizing or Verifying | Writer closed to new frames. Sync, readback or publication is outstanding. | Keep the volume mounted. Allow graceful close to finish even after a timing warning. |
| Failed or Cancelled | No confirmed successful publication | Check space, permissions, source and profile. Retry under a new ID. |
| Incomplete, UUID.partial | Possible prefix. A missing index or truncated group can make even a large file unplayable. | Preserve the original. Inspect an independent copy. Never rename it into the managed library. |
| UUID.webm without matching ownership | Rename may have occurred before directory sync, notification or SQLite commit. May also be unrelated. | Treat as unverified. Check backup and independent decoding. Refresh cannot grant ownership. |
| UUID.removing | Interrupted staged deletion | Preserve the staged file and check backups and user intent before any manual action. |
| File saved, indexing failed | File publication was confirmed. The library transaction failed. | Restore the database path, permissions and free space, then refresh. Discovery alone gives read-only access. |

## Restart procedure

1. Stop other writers and restore the original trusted volume. Use the same user account and recording directory. The default is the Arkabotics subdirectory of the platform Movies location. A custom location uses `--video-dir /absolute/directory`.
2. Start normally. The library worker reconciles files and catalog revisions without decoding thumbnails. Check Live View for review warnings and open the media library. Refresh when idle after restoring a missing volume. The recovery count is advisory. A concurrently active process may still hold a candidate.
3. With the application closed, back up the library and the Qt AppLocalDataLocation folder together. To list observations, an engineer with a SQLite client can run the following on a **copy** of the database. The scope is a hash of the selected directory. These rows carry no authority to move or delete anything.

```sql
SELECT scope,name,bytes,reason,stamp FROM recovery ORDER BY scope,name;
PRAGMA integrity_check;
```

4. Check a copy outside the managed folder with a trusted decoder. Compare frame count, timing and content with independent evidence where available. A successful decode alone cannot establish original completeness. Retain backups through manual review. The application never retries a rename or removes uncertain bytes on restart.
5. For overload, stop competing jobs or select a capable platform. A storage fault warrants inspection of permissions, mount identity, available blocks, quota, file limits and disk errors before retry. Avoid repeated retries on failing media.

A process exit and simulated I/O errors exercise different boundaries from sudden loss of power. There is no guarantee of restoring unwritten samples, repairing a container or recovering a lost directory entry. Windows, removable storage and physical power interruption require separate qualification. See [transaction design](RECORDING_ARCHITECTURE.md) and [validation](MILESTONE_16_VALIDATION_REPORT.md).
