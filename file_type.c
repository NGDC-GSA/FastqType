/*************************************************************************
    > File Name: file_type.c
    > Author: xlzh
    > Mail: xiaolongzhang2015@163.com
    > Created Time: 2022年11月03日 星期四 09时37分12秒
 ************************************************************************/

#include <ctype.h>
#include "file_type.h"
#include "file_read.h"


static const int N_TYPE = 5;

static const type_t TYPE_ARRAY[5] = {
        {0, 2, {0x1f, 0x8b}, "gz"},
        {0, 3, {0x42, 0x5a, 0x68}, "bz2"},
        {0, 2, {0x50, 0x4b}, "zip"},
        {0, 4, {0x52, 0x61, 0x72, 0x21}, "rar"},
        {257, 5, {0x75, 0x73, 0x74, 0x61, 0x72}, "tar"}
};


static char *get_file_basename(char *file_path)
{
    char *start = strrchr(file_path, '/');
    if (start != NULL) return start+1;

    return file_path;
}


static const type_t *get_file_format(const unsigned char *cache, int n_byte)
{
    for (int i=0; i < N_TYPE; i++) {
        int flag = 1;
        const type_t *type_obj = &TYPE_ARRAY[i];

        if (n_byte < type_obj->index+type_obj->len)  /* it can not be 'tar' file */
            continue;

        for (int j=0; j < type_obj->len; j++) {
            if (cache[type_obj->index+j] != type_obj->code[j]) {
                flag = 0; break;
            }
        }
        if (flag == 1) return type_obj;
    }
    return NULL;
}


int file_type_check(const FileObject *file_obj, FILE *err_fp)
{
    int status = 0;

    for (int f_idx=0; f_idx < file_obj->n; f_idx++) {
        /* read 512 bytes from the file and check whether the suffix is accurate */
        unsigned char cache[512];
        char *err_fn = get_file_basename(file_obj->file_name[f_idx]);
        const char *file_name = file_obj->file_name[f_idx];

        FILE *fp = fopen(file_name, "rb");
        if (fp == NULL) {
            fprintf(stderr,
                    "[SysError:file_type_check:007] "
                    "failed to open file of %s\n",
                    err_fn);
            exit(-1);
        }
        int n_byte = (int)fread(cache, 1, 512, fp);
        const type_t *type_obj = get_file_format(cache, n_byte);

        if (type_obj == NULL) {  /* not gz, bz2, zip, rar or tar file */
            status = -1;
            fprintf(err_fp,
                    "[FileError:file_type_check:102] "
                    "unsupported file format (.XXX), only file type of (.gz) and (.bz2) is available (Err: %s)!\n",
                    err_fn);
            continue;
        }

        if (strcmp(type_obj->format, "gz") == 0) {  /* is .gz file */
            gzFile gz_fp = gzopen(file_name, "r");
            if (gz_fp <= 0) {
                fprintf(stderr,
                        "[SysError:file_type_check:005] "
                        "failed to open gzip file of %s!\n",
                        err_fn);
                continue;
            }

            n_byte = gzread(gz_fp, cache, 512);
            if (n_byte < 0) {
                fprintf(err_fp,
                        "[FileError:file_type_check:101] "
                        "unexpected end of fastq file %s (truncated file) is detected!\n",
                        err_fn);
                continue;
            }
            if (cache[0] != '@') {  /* the suffix of the filename has been changed */
                status = -1;
                type_obj = get_file_format(cache, n_byte);
                if (type_obj == NULL)  /* unsupported file format (eg. A.exe.gz -> A.gz) */
                    fprintf(err_fp,
                            "[FileError:file_type_check:103] "
                            "unsupported gzip file format of (.XXX.gz), please do not rename the original suffix of the filename (Err: %s)!\n",
                            err_fn);

                else  /* known file format (eg. A.tar.gz->A.gz; A.rar.gz->A.gz; A.zip.gz->A.gz)*/
                    fprintf(err_fp,
                            "[FileError:file_type_check:104] "
                            "the file format of %s may be (.%s.gz), please do not rename the original suffix of the filename!\n",
                            err_fn, type_obj->format);
            }
            gzclose(gz_fp); fclose(fp);
        }
        else if (strcmp(type_obj->format, "bz2") == 0) {  /* is .bz2 file */
            int bz_error=0;
            fseek(fp, 0, SEEK_SET);
            BZFILE *bz2_fp = BZ2_bzReadOpen(&bz_error, fp, 0, 0, NULL, 0);
            if (bz_error!=BZ_OK && bz_error!=BZ_STREAM_END) {
                fprintf(stderr,
                        "[SysError:file_type_check:004] "
                        "can not open bz2 file of %s!\n",
                        err_fn);
                continue;
            }
            n_byte = BZ2_bzRead(&bz_error, bz2_fp, cache, 512);
            if (bz_error!=BZ_OK && bz_error!=BZ_STREAM_END) {
                fprintf(err_fp,
                        "[FileError:file_type_check:101] "
                        "unexpected end of fastq file %s (truncated file) is detected!\n",
                        err_fn);
                continue;
            }
            if (cache[0] != '@') {  /* the suffix of the filename has been changed */
                status = -1;
                type_obj = get_file_format(cache, n_byte);
                if (type_obj == NULL)  /* unsupported file format (eg. A.exe.gz -> A.gz) */
                    fprintf(err_fp,
                            "[FileError:file_type_check:105] "
                            "unsupported bzip2 file format of (.XXX.bz2), please do not rename the original suffix of the filename (Err: %s)!\n",
                            err_fn);

                else  /* known file format (eg. A.tar.gz->A.gz; A.rar.gz->A.gz; A.zip.gz->A.gz)*/
                    fprintf(err_fp,
                            "[FileError:file_type_check:106] "
                            "the file format of %s may be (.%s.bz2), please do not rename the original suffix of the filename!\n",
                            err_fn, type_obj->format);
            }
            BZ2_bzReadClose(&bz_error, bz2_fp);
        }
        else {  /* may be zip, rar, tar */
            status = -1;
            fprintf(err_fp,
                    "[FileError:file_type_check:107] "
                    "the file format of %s may be (.%s), please do not rename the original suffix of the filename!\n",
                    err_fn, type_obj->format);
        }
    }
    return status;
}


static const char *tag_name(const tag_t tag)
{
    switch (tag)
    {
        case TAG_R1: return "r1";
        case TAG_R2: return "r2";
        case TAG_R3: return "r3";
        case TAG_I1: return "i1";
        case TAG_I2: return "i2";
        default:     return "unknown";
    }
}


static tag_t detect_sc_tag(const char *filename)
{
    for (size_t end = strlen(filename); end >= 4; --end) {
        /* find the tag start, e.g. _r1 */
        const char *p = filename + (end - 4);
        if (p[0] != '_' || (p[3] != '.' && p[3] != '_'))
            continue;

        const int prefix = tolower((unsigned char)p[1]);
        for (tag_t tag = TAG_R1; tag < TAG_COUNT; ++tag) {
            const char *name = tag_name(tag);
            if (prefix == name[0] && p[2] == name[1])
                return tag;
        }
    }

    return TAG_X;
}


static double calc_avg_length(const cache_t *cache)
{
    uint64_t total = 0;
    const read_t *reads = cache->reads;

    for (uint64_t i = 0; i < cache->n; ++i)
        total += reads[i].seq.l;

    return (double)total / (double)cache->n;
}


/* The union of the 14 allowed sets requires R1. With R2 and R3
 * together only I1 is optional. Otherwise, either index is optional. */
static int valid_sc_combination(uint32_t mask)
{
    const uint32_t incompatible = TAG_MASK(TAG_R2) | TAG_MASK(TAG_R3) | TAG_MASK(TAG_I2);
    return (mask & TAG_MASK(TAG_R1)) && (mask & incompatible) != incompatible;
}


/* Return the failed rule, or NULL if the cached means satisfy it. */
static const char *check_sc_lengths(uint32_t mask, const double avg[TAG_COUNT])
{
    const double r1 = avg[TAG_R1], r2 = avg[TAG_R2], r3 = avg[TAG_R3];
    const double i1 = avg[TAG_I1], i2 = avg[TAG_I2];
    const int has_i1 = (mask & TAG_MASK(TAG_I1)) != 0;
    const int has_i2 = (mask & TAG_MASK(TAG_I2)) != 0;

    if (mask & TAG_MASK(TAG_R3)) {
        if (has_i1)
            return r1 >= r3 && r3 > r2 && r2 < i1 ? NULL : "r1 >= r3 > r2 and r2 < i1";
        return r1 >= r3 && r3 > r2 ? NULL : "r1 >= r3 > r2";
    }

    if (has_i1 && has_i2)
        return r2 >= r1 && r1 > i2 && i2 >= i1 ? NULL : "r2 >= r1 > i2 >= i1";
    if (has_i2)
        return r2 >= r1 && r1 > i2 ? NULL : "r2 >= r1 > i2";
    if (has_i1)
        return r2 >= r1 && r1 > i1 ? NULL : "r2 >= r1 > i1";
    return r2 >= r1 ? NULL : "r2 >= r1";
}


int single_cell_check(const FileObject *file_obj, const cache_t *fastq_cache)
{
    if (file_obj->n < 1 || file_obj->n > 4) {
        fprintf(stderr,
                "[FormatError:single_cell_check:213] "
                "expected 1 to 4 single-cell files, but got %d!\n",
                file_obj->n);
        return -1;
    }

    uint32_t mask = 0;
    const cache_t *by_tag[TAG_COUNT] = {0};

    for (int i = 0; i < file_obj->n; ++i) {
        const char *file_name = get_path_basename(file_obj->file_name[i]);
        const tag_t tag = detect_sc_tag(file_name);
        if (tag == TAG_X) {
            fprintf(stderr,
                    "[FormatError:single_cell_check:214] "
                    "unrecognized read tag is detected from %s!\n", file_name);
            return -2;
        }
        if (mask & TAG_MASK(tag)) {
            fprintf(stderr,
                    "[FormatError:single_cell_check:215] "
                    "duplicated tag (%s) is detected!\n", tag_name(tag));
            return -3;
        }
        mask |= TAG_MASK(tag);
        by_tag[tag] = &fastq_cache[i];
    }

    if (!valid_sc_combination(mask)) {
        fprintf(stderr,
                "[FormatError:single_cell_check:216] "
                "unsupported single-cell tag combination!\n");
        return -4;
    }

    /* Single-end sets have no cross-file length constraints. */
    if (!(mask & TAG_MASK(TAG_R2))) return 0;

    double avg[TAG_COUNT] = {0};
    for (tag_t tag = TAG_R1; tag < TAG_COUNT; ++tag) {
        if (by_tag[tag]) avg[tag] = calc_avg_length(by_tag[tag]);
    }

    const char *expected = check_sc_lengths(mask, avg);
    if (!expected) return 0;

    fprintf(stderr,
            "[FormatError:single_cell_check:217] "
            "incorrect single-cell file order detected!\n");

    fprintf(stderr, "[*] Library Type : Single Cell %s (r1/r2",
            (mask & TAG_MASK(TAG_R3)) ? "Type2" : "Type1");

    for (tag_t tag = TAG_R3; tag < TAG_COUNT; ++tag) {
        if (by_tag[tag]) fprintf(stderr, "/%s", tag_name(tag));
    }
    fprintf(stderr, ")\n");
    fprintf(stderr, "[*] Expected     : %s\n", expected);
    fprintf(stderr, "[*] Observed     :");
    for (tag_t tag = TAG_R1; tag < TAG_COUNT; ++tag) {
        if (by_tag[tag]) fprintf(stderr, " %s(%.4f)", tag_name(tag), avg[tag]);
    }
    fputc('\n', stderr);
    return -5;
}
