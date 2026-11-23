# FileSizeCheck

`FILE_SIZE` latch + sized read — no blind reads.

Write P1 (create `"w"`), append P2 (`"a"` → legacy `0x04`), query `fileSize()`
(status-result latch), read exactly that many bytes and verify P1+P2.

Prints `FILE_SIZE=...` + `PASS`.



