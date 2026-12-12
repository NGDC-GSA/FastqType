/*************************************************************************
    > File Name: file_type.h
    > Author: xlzh
    > Mail: xiaolongzhang2015@163.com
    > Created Time: 2022年11月03日 星期四 09时36分35秒
 ************************************************************************/

#ifndef __FILE_TYPE_H
#define __FILE_TYPE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <zlib.h>
#include <bzlib.h>
#include "file_read.h"


typedef struct __type_t {
    uint32_t index;
    uint32_t len;
    uint8_t code[8];
    char format[8];
} type_t;


typedef enum {
    TAG_X = -1,  // Unknown tag
    TAG_R1,      // _r1
    TAG_R2,      // _r2
    TAG_R3,      // _r3
    TAG_I1,      // _i1
    TAG_I2,      // _i2
    TAG_COUNT
} tag_t;


#define TAG_MASK(tag) (1u << (tag))

/*!
  @function: validate file format and detect renamed file extensions
  @param  file_obj  the file object containing file paths
  @param  err_fp    FILE stream for reporting format errors (typically stderr)
  @return           status: 0 -> OK, -1 -> format error detected
  @discussion:
    For each file, reads the first 512 bytes and matches them against
    known magic-number signatures (gz, bz2, zip, rar, tar). Compressed
    files (.gz / .bz2) are further decompressed to verify that the
    underlying content starts with '@' — the FASTQ record marker.

    If the decompressed content does NOT start with '@', the file's
    original extension has likely been renamed (e.g. A.tar.gz -> A.gz).
    In that case the function infers the true format from the magic
    bytes and reports a descriptive error to err_fp.
 */
int file_type_check(const FileObject *file_obj, FILE *err_fp);


/*!
  @function: validate a single-cell submission independently of file order
  @param  file_obj     input paths with case-insensitive read tags
  @param  fastq_cache  nonempty caches in file order (up to CACHE_SIZE reads each)
  @return              0 on success, negative on a format error
  @discussion:
    The rightmost _R1, _R2, _R3, _I1 or _I2 followed by '.' or '_' wins.
    Check the tag set for all submissions. Only sets containing R2 require
    comparisons of average read lengths.
 */
int single_cell_check(const FileObject *file_obj, const cache_t *fastq_cache);


#endif //__FILE_TYPE_H
