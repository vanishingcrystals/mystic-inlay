#!/bin/bash
# faust -> C++ -> a tiny file-writing architecture
set -e; cd "$(dirname "$0")"
cat > /tmp/arch.cpp <<'A'
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <algorithm>
struct Meta { void declare(const char*, const char*) {} };
struct UI { void openVerticalBox(const char*) {} void closeBox() {} };
struct dsp { virtual ~dsp() {} };
#define FAUSTFLOAT float
<<includeIntrinsic>>
<<includeclass>>
int main(int, char **v) { static mydsp d; d.init(48000); int n = int(atof(v[1]) * 48000); std::vector<float> a(n), b(n); float *o[2] = { a.data(), b.data() }; d.compute(n, nullptr, o);
 FILE *f = fopen(v[2], "wb"); for (int i = 0; i < n; i++) { float s[2] = { a[i], b[i] }; fwrite(s, 4, 2, f); } fclose(f); }
A
faust -a /tmp/arch.cpp -o /tmp/bell.cpp bell.dsp && g++ -O2 -w -o ../../build/bell /tmp/bell.cpp
../../build/bell 2.6 /tmp/bell.raw && sox -t f32 -r 48000 -c 2 /tmp/bell.raw -e float -b 32 "$1" fade t 0 2.6 .4 norm -4
