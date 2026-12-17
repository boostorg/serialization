# Security policy

This document says what Boost.Serialization treats as a security
vulnerability, and how to report one.

## The trust model

**Archives are trusted input.** An archive decides which registered
types are constructed, how many objects and elements are allocated,
and how pointers are linked to each other. Whether the result is safe
to use depends on invariants only the application knows, so the library
can't check it. A program must only load archives that it, or a party
it trusts, has written, and that haven't been altered since.

This covers every archive class (text, binary, XML, their wide variants
and polymorphic archives), and every way of obtaining one: from a file,
over a network, from a database, etc.

**The values a program saves need not be trusted.** A program often
saves data which came from outside, such as a string a user typed. The
library must write every value so that loading the archive gives back
exactly that value. If a value can change the structure of the archive
when it is loaded, for instance a string which ends an XML element
early, that is a vulnerability.

The following are trusted as well: the program's own types, their
serialization functions and registrations, the streams and stream
buffers it passes to the archives, and the build environment.

## What is a vulnerability

A vulnerability is a defect which lets someone who doesn't control a
trusted input make the library violate memory safety, run code, or
expose or alter data. In particular:

- a defect when loading an archive which the library itself wrote from
  valid objects, with the same archive class, on a platform where that
  archive class is supported;
- a saved value which, as described above, changes the structure of the
  archive or is loaded back as a different value;
- a memory-safety defect on an error path while loading such an
  archive, for instance when an allocation fails, or when the stream or
  the program's own serialization functions throw.

## What isn't a vulnerability

Anything that happens when a program loads an archive which is
malformed, truncated, corrupted or deliberately crafted. This includes
crashes, out-of-bounds reads and writes, memory leaks, excessive
allocations or running time, type confusion, and objects in an invalid
state.

We still try to reject malformed archives, by throwing
`archive_exception`. These checks are hardening, not a security
boundary: they catch corruption and some crafted input cheaply, but
they can't make loading an untrusted archive safe. A malformed archive
which they don't catch is a bug; please report it as an ordinary
[issue](https://github.com/boostorg/serialization/issues). We fix such
bugs in public, without advisories or CVEs.

Not a vulnerability either: loading an archive with a program whose
types or serialization functions differ from those of the program which
wrote it, beyond what [class versioning](doc/tutorial.html#versioning)
supports, and loading a native binary archive on a platform other than
the one which wrote it.

## Loading data from untrusted sources

If your program has to load data from a source it doesn't trust,
authenticate the data before handing it to an archive, for instance
with a message authentication code or a digital signature whose key the
sender can't forge. Note that encryption alone doesn't authenticate:
an attacker can still alter or replace the encrypted data. If you can't
authenticate the data, use a format designed for untrusted input
instead of Boost.Serialization.

## Reporting a vulnerability

Please report vulnerabilities privately, through
[GitHub's private vulnerability reporting](https://github.com/boostorg/serialization/security/advisories/new),
not in a public issue. Include the Boost version, the compiler and
platform, the archive class, and a program which shows the problem
using only the documented interface of the library.

We'll acknowledge the report, and agree with you on a fix and on when to
disclose it. For vulnerabilities in the scope of this policy we publish
a GitHub security advisory and request a CVE.

## Supported versions

Fixes go into the next Boost release. Boost normally doesn't publish
patch releases of earlier versions, so, to help distributions patch
theirs, the advisory names the affected Boost versions, the commit
which fixes the vulnerability and, where we can find it, the commit
which introduced it.
