# UCS-X Portability

UCS-X is kernel-agnostic and OS-agnostic: the library depends on neither a
particular kernel (OpenWindows, Windows, Linux, ...) nor an operating system
at all. It is C11 and uses only the C standard library surface listed below,
with memory allocation abstracted behind a pluggable allocator.

## 1. What the library depends on

| Dependency | Notes |
| --- | --- |
| C11 compiler | GCC, Clang and MSVC are supported by the CMake build |
| `<stdint.h>`, `<stddef.h>`, `<stdbool.h>`, `<limits.h>` | Freestanding C headers |
| `<string.h>` functions | `memcpy`, `memmove`, `memcmp`, `memset`, `strlen`, `strcmp`, `strncmp`, `strchr`, `strstr`, `memchr` |
| Memory allocation | Through `ucsx_alloc.h`; no direct `malloc` in the library |

The library does **not** use:

- `<stdio.h>` or any formatted output (the CLI and tests do, not the library);
- files, sockets, processes, threads, time or locale;
- OS or kernel APIs of any kind;
- platform byte order: the encoding forms use host `uint16_t`/`uint32_t`
  units, and byte order appears only in the explicit LE/BE schemes.

The Unicodoid SDK it builds on is portable C11 as well.

## 2. Pluggable allocator

Every allocation goes through the interface in `include/ucsx/ucsx_alloc.h`:

```c
ucsx_allocator_t hooks = { my_alloc, my_realloc, my_free, my_context };
ucsx_set_allocator(&hooks);
/* ... use the library ... */
ucsx_set_allocator(NULL); /* back to the default */
```

The default allocator uses the C library. Compile with `UCSX_NO_LIBC_ALLOC`
to remove that reference entirely: the default allocator then fails (returns
NULL) until an allocator is installed, which is the right behaviour for a
kernel that has its own heap.

Installing an allocator is process-global and not thread-safe against
concurrent allocation; install it during single-threaded startup.

## 3. Freestanding recipe

```
cc -std=c11 -ffreestanding -DUCSX_NO_LIBC_ALLOC -Iinclude -c src/*.c
```

Then, at startup:

```c
ucsx_allocator_t kernel_alloc = { kmalloc, krealloc, kfree, NULL };
ucsx_set_allocator(&kernel_alloc);
```

If the target's runtime does not provide the `<string.h>` functions, supply
them (many kernels already do) or let the compiler lower them to builtins
(`-fno-builtin` must then not be used for `memcpy` and friends).

## 4. Hosted use

The CLI (`ucsxconv`) and the test suites are ordinary hosted C programs and
need `<stdio.h>` and the C library. They are not part of a kernel build.

## 5. Verified environments

The library is built and tested on Windows with MinGW GCC 15 and Clang 23
(the CTest suites, plus ASan/UBSan runs). Because nothing platform-specific
is used, any conforming C11 environment is expected to work; the project does
not claim a certified conformance matrix.

## 6. Kernel integration notes

- No global constructors, no hidden state except the allocator pointer.
- All buffers are caller-provided or explicitly allocated through the
  allocator; there is no static mutable working memory.
- Functions are reentrant as long as the allocator is.
- The encoding forms are endianness-neutral; the LE/BE schemes are explicit.
