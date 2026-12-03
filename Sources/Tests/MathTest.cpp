/* The gameplay math is the same to the last bit in every build.

   Lockstep co-op, demos and saves need every build (every platform, CPU and
   compiler) to compute the same floats. Each case runs fixed inputs through one
   part of the math gameplay uses and hashes the exact bits of every result; the
   hash has to be the one written in the case. A case that fails says where a build
   parts ways: musl's libm (se1m_*), the engine's angle functions, rounding to
   integers, vectors and matrices, quaternions, or plain float arithmetic stepped
   like physics.

   When the gameplay math changes on purpose, the hashes a failing run prints are
   the new reference (and the test demos need recording again, tools/record-demo.sh).
   The inputs come from an integer generator, so they are the same bits everywhere. */

#include <doctest/doctest.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <Engine/Base/Base.h>
#include <Engine/Base/Types.h>
#include <Engine/Base/Assert.h>
#include <Engine/Math/Functions.h>
#include <Engine/Math/Vector.h>
#include <Engine/Math/Matrix.h>
#include <Engine/Math/Quaternion.h>
#include <Engine/Math/Geometry.h>

namespace {

// FNV-1a over the bytes of each result, shown in hex
struct Hash {
  uint64_t h = 0xcbf29ce484222325ULL;
  void Bytes(const void *pv, size_t ct) {
    const uint8_t *pub = (const uint8_t *)pv;
    for (size_t i = 0; i < ct; i++) { h ^= pub[i]; h *= 0x100000001b3ULL; }
  }
  void Add(double d) { Bytes(&d, sizeof(d)); }
  void Add(float f) { Bytes(&f, sizeof(f)); }
  void Add(int32_t i) { Bytes(&i, sizeof(i)); }
  void Add(const FLOAT3D &v) { Add(v(1)); Add(v(2)); Add(v(3)); }
  void Add(const FLOATmatrix3D &m) {
    for (INDEX i = 1; i <= 3; i++) for (INDEX j = 1; j <= 3; j++) Add(m(i, j));
  }
  std::string Hex(void) const {
    char str[32];
    snprintf(str, sizeof(str), "%016llx", (unsigned long long)h);
    return str;
  }
};

// the inputs: an integer generator (the same on every machine) scaled into a range
uint64_t _ulSeed;
uint32_t Next(void)
{
  _ulSeed = _ulSeed*6364136223846793005ULL + 1442695040888963407ULL;
  return (uint32_t)(_ulSeed >> 32);
}
double Rnd(double dMin, double dMax)
{
  return dMin + (dMax - dMin)*(Next()*(1.0/4294967296.0));
}
float RndF(float fMin, float fMax) { return (float)Rnd(fMin, fMax); }
// three inputs in a vector, drawn in order: the order a call's arguments are
// evaluated in is unspecified (GCC goes right to left on x86, left to right on ARM)
FLOAT3D RndV(float fMin1, float fMax1, float fMin2, float fMax2, float fMin3, float fMax3)
{
  const float f1 = RndF(fMin1, fMax1);
  const float f2 = RndF(fMin2, fMax2);
  const float f3 = RndF(fMin3, fMax3);
  return FLOAT3D(f1, f2, f3);
}

const int CT_INPUTS = 20000;

}  // namespace

TEST_CASE("musl's libm (se1m_*) gives the same bits")
{
  // over the functions' usual ranges, and near the edges of their domains
  Hash h;
  _ulSeed = 1;
  for (int i = 0; i < CT_INPUTS; i++) {
    const double x = Rnd(-1000.0, 1000.0), s = Rnd(-10.0, 10.0), u = Rnd(-1.0, 1.0);
    h.Add(se1m_sin(x)); h.Add(se1m_cos(x)); h.Add(se1m_tan(s));
    h.Add(se1m_sin(s*1e-6)); h.Add(se1m_cos(x*1e6));
    h.Add(se1m_asin(u)); h.Add(se1m_acos(u)); h.Add(se1m_atan(x)); h.Add(se1m_atan2(s, u));
    h.Add(se1m_exp(s*7)); h.Add(se1m_log(x < 0 ? -x : x)); h.Add(se1m_log(Rnd(0.0, 2.0)));
    h.Add(se1m_pow(Rnd(0.0, 100.0), s)); h.Add(se1m_pow(2.0, s*10));
  }
  CHECK(h.Hex() == "9f1d27f16ee5a5b7");
}

TEST_CASE("the engine's angle functions give the same bits")
{
  // in degrees and FLOATs, as gameplay calls them
  Hash h;
  _ulSeed = 2;
  for (int i = 0; i < CT_INPUTS; i++) {
    const ANGLE a = RndF(-720.0f, 720.0f);
    const FLOAT f = RndF(-1.0f, 1.0f), y = RndF(-50.0f, 50.0f), x = RndF(-50.0f, 50.0f);
    h.Add(Sin(a)); h.Add(Cos(a)); h.Add(Tan(a*0.1f));
    h.Add(SinFast(a)); h.Add(CosFast(a));
    h.Add(ASin(f)); h.Add(ACos(f)); h.Add(ATan(y)); h.Add(ATan2(y, x));
    h.Add(WrapAngle(a)); h.Add(NormalizeAngle(a)); h.Add(RadAngle(a));
    h.Add(Sqrt(x*x + y*y));
  }
  CHECK(h.Hex() == "a04147b58e3b398a");
}

TEST_CASE("rounding to integers gives the same results")
{
  // with exact halves (ties) on purpose
  Hash h;
  _ulSeed = 3;
  for (int i = 0; i < CT_INPUTS; i++) {
    const FLOAT f = RndF(-10000.0f, 10000.0f);
    const FLOAT fHalf = (FLOAT)((int32_t)(Next() % 2001) - 1000) + 0.5f;
    h.Add((int32_t)FloatToInt(f)); h.Add((int32_t)FloatToInt(fHalf));
    h.Add((int32_t)floorf(f)); h.Add((int32_t)ceilf(f)); h.Add((int32_t)f);
    // truncation of anything, the int range's edges and beyond included
    h.Add((int32_t)TruncToInt(Rnd(-4e9, 4e9))); h.Add((int32_t)TruncToInt(f*1e6));
  }
  const double adEdge[] = { 1.0/0.0, -1.0/0.0, 0.0/0.0, 2147483647.9, 2147483648.0,
                            -2147483648.9, -2147483649.0, 1e300, -1e300 };
  for (size_t i = 0; i < sizeof(adEdge)/sizeof(adEdge[0]); i++) {
    h.Add((int32_t)TruncToInt(adEdge[i]));
  }
  CHECK(h.Hex() == "c4f3d6d9cf540b92");
}

TEST_CASE("vectors and matrices give the same bits")
{
  // rotations, products, lengths and normals
  Hash h;
  _ulSeed = 4;
  for (int i = 0; i < CT_INPUTS; i++) {
    const ANGLE3D a = RndV(-180.0f, 180.0f, -90.0f, 90.0f, -180.0f, 180.0f);
    FLOAT3D v = RndV(-100.0f, 100.0f, -100.0f, 100.0f, -100.0f, 100.0f);
    const FLOAT3D w = RndV(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
    FLOATmatrix3D m;
    MakeRotationMatrix(m, a);
    h.Add(m);
    h.Add(v*m); h.Add(v*w); h.Add(v.Length()); h.Add(FLOAT3D(v).SafeNormalize());
    h.Add((FLOAT)(v%w));
    FLOATmatrix3D mInv = !m;
    h.Add(m*mInv);
  }
  CHECK(h.Hex() == "272ff4e2f0ea53dd");
}

TEST_CASE("quaternions give the same bits")
{
  // from Euler angles, interpolated, back to matrices (animation)
  Hash h;
  _ulSeed = 5;
  for (int i = 0; i < CT_INPUTS; i++) {
    FLOATquat3D q1, q2;
    q1.FromEuler(RndV(-180.0f, 180.0f, -90.0f, 90.0f, -180.0f, 180.0f));
    q2.FromEuler(RndV(-180.0f, 180.0f, -90.0f, 90.0f, -180.0f, 180.0f));
    FLOATquat3D q = Slerp(RndF(0.0f, 1.0f), q1, q2);
    FLOATmatrix3D m;
    q.ToMatrix(m);
    h.Add(q.q_w); h.Add(q.q_x); h.Add(q.q_y); h.Add(q.q_z);
    h.Add(m);
  }
  CHECK(h.Hex() == "7515831b8e09b2df");
}

TEST_CASE("float arithmetic stepped like physics gives the same bits")
{
  // where extra precision in registers (the x87 FPU) or fused multiply-adds would
  // change the result, the error accumulates
  Hash h;
  _ulSeed = 6;
  for (int iBody = 0; iBody < 200; iBody++) {
    FLOAT3D vPos = RndV(-100.0f, 100.0f, 0.0f, 50.0f, -100.0f, 100.0f);
    FLOAT3D vVel = RndV(-20.0f, 20.0f, -5.0f, 30.0f, -20.0f, 20.0f);
    const FLOAT3D vGravity(0.0f, -30.0f, 0.0f);
    const FLOAT fDrag = RndF(0.9f, 1.0f), fDT = 1.0f/20.0f;
    for (int iTick = 0; iTick < 400; iTick++) {
      vVel = (vVel + vGravity*fDT)*fDrag;
      vPos += vVel*fDT;
      if (vPos(2) < 0.0f) { vPos(2) = -vPos(2)*0.5f; vVel(2) = -vVel(2)*0.7f; }
      const FLOAT fSpeed = vVel.Length();
      if (fSpeed > 25.0f) { vVel *= 25.0f/fSpeed; }
    }
    h.Add(vPos); h.Add(vVel);
  }
  CHECK(h.Hex() == "f587888e7a8b6aae");
}
