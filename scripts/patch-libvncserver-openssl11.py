#!/usr/bin/env python3
"""Patch libvncserver 0.9.14 sources so they compile against OpenSSL 1.1.1.

The OpenSSL-for-iPhone build produces OpenSSL 1.1.1w headers configured with
OPENSSL_MIN_API=0x10100000L, which hides the pre-1.1 compatibility macros
(CRYPTO_set_locking_callback, SSL_load_error_strings, SSLeay_version, ...)
and no longer pulls <openssl/bn.h> in transitively.

Usage: patch-libvncserver-openssl11.py <path-to-libvncserver-source>
"""
import pathlib
import sys

root = pathlib.Path(sys.argv[1])

# 1. common/crypto_openssl.c uses BN_* without including <openssl/bn.h>.
p = root / "common/crypto_openssl.c"
s = p.read_text()
if "openssl/bn.h" not in s:
    s = s.replace(
        "#include <openssl/dh.h>",
        "#include <openssl/dh.h>\n#include <openssl/bn.h>",
        1,
    )
    p.write_text(s)
    print("patched crypto_openssl.c (openssl/bn.h)")

# 2. libvncclient/tls_openssl.c uses legacy locking callbacks and SSLeay init.
p = root / "libvncclient/tls_openssl.c"
s = p.read_text()
changed = False

old_guard = "#if defined(LIBVNCSERVER_HAVE_LIBPTHREAD) || defined(LIBVNCSERVER_HAVE_WIN32THREADS)"
new_guard = (
    "/* scrcpy: OpenSSL >= 1.1 removed the legacy locking callbacks and now\n"
    " * does its own locking internally; keep the no-op InitLockingCb below. */\n"
    "#if 0 /* was: " + old_guard[1:] + " */"
)
if old_guard in s:
    s = s.replace(old_guard, new_guard, 1)
    changed = True

old_init = """  SSL_load_error_strings();
  SSLeay_add_ssl_algorithms();
  RAND_load_file("/dev/urandom", 1024);

  rfbClientLog("OpenSSL version %s initialized.\\n", SSLeay_version(SSLEAY_VERSION));"""
new_init = """#if OPENSSL_VERSION_NUMBER >= 0x10100000L
  /* SSLeay_add_ssl_algorithms()/SSL_load_error_strings() are compatibility
   * macros only visible with OPENSSL_API_COMPAT < 1.1. OPENSSL_MIN_API is
   * pinned to 0x10100000L by the generated headers, so init explicitly. */
  OPENSSL_init_ssl(OPENSSL_INIT_LOAD_SSL_STRINGS | OPENSSL_INIT_LOAD_CRYPTO_STRINGS, NULL);
  RAND_load_file("/dev/urandom", 1024);
  rfbClientLog("OpenSSL version %s initialized.\\n", OpenSSL_version(OPENSSL_VERSION));
#else
  SSL_load_error_strings();
  SSLeay_add_ssl_algorithms();
  RAND_load_file("/dev/urandom", 1024);
  rfbClientLog("OpenSSL version %s initialized.\\n", SSLeay_version(SSLEAY_VERSION));
#endif"""
if old_init in s:
    s = s.replace(old_init, new_init, 1)
    changed = True

if changed:
    p.write_text(s)
    print("patched tls_openssl.c (OpenSSL 1.1 API)")