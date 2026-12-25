# Spin & Win — Win32 descriptor and stream I/O

> Manual reconstruction from the generated instruction-level C. This documents the CRT-style file-descriptor layer used below the game's buffered stream object. It is not a replacement for the runtime and does not prove the entire stream implementation equivalent.

## File-descriptor table

The low-level read, seek, and close routines use a descriptor table rooted at 0x00919C60, with the descriptor limit/count at 0x00919D60.

For descriptor fd, the observed lookup is:

- Reject when fd >= MEM32(0x00919D60).
- Select the block pointer at 0x00919C60 + (fd >> 5) * 4.
- Select the record at block_pointer + (fd & 0x1F) * 8.
- The first DWORD is the OS HANDLE.
- The byte at record +4 contains state flags; bit 0x01 is required for a valid/open descriptor.
- The byte at record +5 is used as pending-character state by the text-mode read path.

This is a 32-entry-per-block descriptor table, not the image stream's outer buffered-stream object. The handle resolver sub_0041A6C2 is reused by seek and close.

## Read: sub_00417972

The recovered signature is effectively:

```c
int32_t read_fd(uint32_t fd, void *destination, uint32_t byte_count);
```

The routine validates the descriptor, then issues the Win32 call through IAT 0x0041D09C:

```c
ReadFile(handle, destination, byte_count, &bytes_read, NULL);
```

The important observed behavior is:

- A zero requested byte count returns zero.
- An invalid descriptor or a descriptor without state bit 0x01 returns -1 and records CRT error 9.
- A failed ReadFile is followed by GetLastError at IAT 0x0041D0A8. Error value 5 is explicitly mapped to CRT error 9; other errors pass through the common Win32-to-CRT mapper sub_0041A4D5.
- The ordinary path returns the number of bytes supplied by ReadFile.
- A separate mode-dependent path uses the pending byte at record +5, examines CR (0x0D) and LF (0x0A), recognizes Ctrl+Z (0x1A) as a text EOF marker, and can call the seek routine to put a byte back. Thus the read result can be a translated count rather than the raw OS byte count.

The generated trace contains CR/LF and Ctrl+Z branches for text-mode streams. The image readers open the shared file path using the exact binary mode string `"rb"` at VA `0x004236AC`, so those text translations are not part of this image-reading path. The raw-byte whole-file adapter therefore matches the file-content semantics of binary mode, though it still does not reproduce the original buffered-stream state and refill/consume behavior.

## Seek: sub_00418052

The recovered signature is effectively:

```c
int32_t seek_fd(uint32_t fd, int32_t distance, uint32_t move_method);
```

The routine:

1. Validates the descriptor using the same table and open-state bit.
2. Resolves the OS handle through sub_0041A6C2.
3. Calls SetFilePointer(handle, distance, NULL, move_method) through IAT 0x0041D094.
4. If the result is 0xFFFFFFFF, calls GetLastError to distinguish a real failure from a valid file position whose low DWORD is 0xFFFFFFFF.
5. On success, clears state bit 0x02 in the descriptor record and returns the resulting position.
6. On failure, maps the Win32 error and returns -1. An invalid descriptor sets CRT error 9.

This helper accepts only a low DWORD distance; it passes a null high-distance pointer to SetFilePointer. The whole-file adapter uses a related host-side seek wrapper, but it adds explicit size accounting and is not byte-for-byte the same descriptor API.

## Close: sub_004162A1

The close routine validates the descriptor and obtains its OS handle. For descriptor numbers 1 and 2, it compares the handle against the handles resolved for those two standard descriptors; an aliased standard handle is not passed to CloseHandle. Other handles are closed through IAT 0x0041D0A4.

After the close decision, sub_0041A648 releases/clears the descriptor slot. A failed CloseHandle is reported through GetLastError and the common error mapper. The routine then returns success or failure according to that result.

## Relationship to the readable C backend

spinwin_win32_file_read_all currently opens one Win32 handle, queries its size, rewinds, reads bounded raw blocks, and closes the handle. This is a deliberate host adapter for the recovered BMP, ILBM, and GFX memory decoders. It does not currently recreate:

- the descriptor-table allocation and per-descriptor state flags;
- the original buffered-stream refill/consume policy;
- text-mode CR/LF and Ctrl+Z translation;
- the original stream error and pending-character state across separate reads.

The image assets are opened with the verified `"rb"` mode string at VA `0x004236AC`. Raw-byte loading is therefore consistent with the original's binary mode. The whole-file adapter remains a host-side simplification because it does not recreate descriptor allocation, buffered read/refill behavior, or all CRT error-state transitions.
