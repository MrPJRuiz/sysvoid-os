#include <assert.h>
#include <math.h>
#include <string.h>
#include <tiffio.h>

extern int CoinInitSolver(const char *);
extern void *CoinCreateProblem(const char *);
extern int CoinLoadProblem(void *, int, int, int, int, int, double, double *,
                           double *, double *, const char *, double *, double *,
                           int *, int *, int *, double *, char **, char **, const char *);
extern int CoinLoadInteger(void *, const char *);
extern int CoinOptimizeProblem(void *, int);
extern int CoinGetSolutionStatus(void *);
extern double CoinGetObjectValue(void *);
extern int CoinUnloadProblem(void *);
extern int CoinFreeSolver(void);

static void solver(void) {
    // Maximize 3x + 2y with integer x, y >= 0 and 2x + 2y <= 5.
    // The relaxed optimum is 7.5, the integer optimum is 6.
    double cost[] = {3, 2}, lower[] = {0, 0}, upper[] = {5, 5};
    double rhs[] = {5}, values[] = {2, 2};
    int begin[] = {0, 1, 2}, count[] = {1, 1}, index[] = {0, 0};
    assert(CoinInitSolver("") == 0);
    void *p = CoinCreateProblem("integer");
    assert(p);
    assert(CoinLoadProblem(p, 2, 1, 2, 0, -1, 0, cost, lower, upper, "L",
                           rhs, NULL, begin, count, index, values, NULL, NULL, "cost") == 0);
    assert(CoinLoadInteger(p, "II") == 0);
    assert(CoinOptimizeProblem(p, 0) == 0);
    assert(CoinGetSolutionStatus(p) == 0);
    assert(fabs(CoinGetObjectValue(p) - 6) < 1e-6);
    CoinUnloadProblem(p);
    CoinFreeSolver();
}

static void jbig(void) {
    unsigned char original[128], decoded[128];
    for (unsigned i = 0; i < sizeof(original); ++i) original[i] = i * 13;
    TIFF *out = TIFFOpen("roundtrip.tif", "w");
    assert(out);
    assert(TIFFSetField(out, TIFFTAG_IMAGEWIDTH, 64));
    assert(TIFFSetField(out, TIFFTAG_IMAGELENGTH, 16));
    assert(TIFFSetField(out, TIFFTAG_BITSPERSAMPLE, 1));
    assert(TIFFSetField(out, TIFFTAG_SAMPLESPERPIXEL, 1));
    assert(TIFFSetField(out, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISWHITE));
    assert(TIFFSetField(out, TIFFTAG_ROWSPERSTRIP, 16));
    assert(TIFFSetField(out, TIFFTAG_COMPRESSION, COMPRESSION_JBIG));
    assert(TIFFWriteEncodedStrip(out, 0, original, sizeof(original)) == sizeof(original));
    TIFFClose(out);
    TIFF *in = TIFFOpen("roundtrip.tif", "r");
    assert(in);
    assert(TIFFReadEncodedStrip(in, 0, decoded, sizeof(decoded)) == sizeof(decoded));
    assert(memcmp(original, decoded, sizeof(decoded)) == 0);
    TIFFClose(in);
}

int main(void) {
    jbig();
    solver();
    return 0;
}
