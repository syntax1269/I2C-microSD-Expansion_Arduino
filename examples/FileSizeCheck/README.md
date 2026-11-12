# FileSizeCheck

`FILE_SIZE` latch + sized read — no blind reads.

Write P1 (create `"w"`), append P2 (`"a"` → legacy `0x04`), query `fileSize()`
(status-result latch, v18.7.3), read exactly that many bytes and verify P1+P2.

Prints `FILE_SIZE=...` + `PASS`.



