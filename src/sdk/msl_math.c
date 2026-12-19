/*
 * msl_math: the game's own maths library (MSL's fdlibm: sin, cos, tan, acos, atan2, pow and the
 * kernels under them), copied from the decomp's matching sources.
 *
 * The bridge used to hand these calls to the host's C library, whose last bits differ from
 * fdlibm's and from one host to another (Apple's atan2 differs from fdlibm's on one in six of
 * the stick's directions, newlib's on the Vita on others). A facing the game truncates from an
 * angle then lands one unit apart now and then, and the Vita's replays part from the Mac's.
 * These copies give every host retail's numbers (config/bridge.json excludes them).
 *
 * Changes from the decomp's sources: words of a double are read through FD_HIGH and FD_LOW
 * (the high word comes second on a little-endian host); the label constants are written as
 * literals (decision 0040: the DOL's .sdata2 doubles, the atan and tan coefficient tables and
 * the float_nan and fdlibm_huge_value bit patterns); errno (lbl_80347C10, which nothing in the
 * port reads) is msl_errno; a unit's statics and macros carry its address. Each unit is fused
 * as retail built it (the decomp's cflag_overrides.json, -fp_contract on), the rest are not.
 */
#pragma STDC FP_CONTRACT OFF

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define FD_HIGH(x) (((int *)&(x))[0])
#define FD_LOW_INT(x) (((int *)&(x))[1])
#define FD_LOW_U(x) (((unsigned *)&(x))[1])
#else
#define FD_HIGH(x) (((int *)&(x))[1])
#define FD_LOW_INT(x) (((int *)&(x))[0])
#define FD_LOW_U(x) (((unsigned *)&(x))[0])
#endif

static const unsigned fd_float_nan = 0x7FFFFFFF;  /* float_nan (0x803469B8) */
static const unsigned fd_huge_value = 0x7F800000; /* fdlibm_huge_value (0x803469BC) */
static int msl_errno;                             /* lbl_80347C10: pow sets EDOM (0x21) */

static inline double __fabs(double value)
{
    return __builtin_fabs(value);
}

/* As skies_prelude.h: the exact reciprocal square root seeds the callers' Newton steps. */
static inline double __frsqrte(double value)
{
    return 1.0 / __builtin_sqrt(value);
}

/* floor: the bridge's (exact on every host). */
extern double fn_802623AC(double value);

/* The kernels, ahead of their callers. */
double fn_8025F868(double x);
double fn_8025FB78(double y, double x);
double fn_80260144(double x, double y);
int fn_802609D0(double x, double *y);
double fn_80260D70(double x, double y);
int fn_80260E64(double *x, double *y, int e0, int nx, int prec, const int *ipio2);
double fn_80261CB8(double x, double y, int iy);
double fn_80261D58(double x, double y, int iy);
double fn_80261F6C(double x);
double fn_802622B0(double magnitude, double sign);
double fn_80262580(double value, int scale);

/* The atan (lbl_802DA818: atanhi, atanlo, aT) and tan (lbl_802DA7B0: T) coefficient tables. */
static const double tan_table[] = {0.3333333333333341, 0.13333333333320124, 0.05396825397622605, 0.021869488294859542, 0.0088632398235993, 0.0035920791075913124, 0.0014562094543252903, 0.0005880412408202641, 0.0002464631348184699, 7.817944429395571e-05, 7.140724913826082e-05, -1.8558637485527546e-05, 2.590730518636337e-05};
static const double atan_table[] = {0.4636476090008061, 0.7853981633974483, 0.982793723247329, 1.5707963267948966, 2.2698777452961687e-17, 3.061616997868383e-17, 1.3903311031230998e-17, 6.123233995736766e-17, 0.3333333333333293, -0.19999999999876483, 0.14285714272503466, -0.11111110405462356, 0.09090887133436507, -0.0769187620504483, 0.06661073137387531, -0.058335701337905735, 0.049768779946159324, -0.036531572744216916, 0.016285820115365782};

/* --- 0x8025F868: __ieee754_acos --- */
#pragma STDC FP_CONTRACT ON
#define NAN_VALUE (*(const float *)&fd_float_nan)
#define HUGE_VALUE (*(const float *)&fd_huge_value)

static const double one_8025F868 = 1.00000000000000000000e+00;
static const double pi_8025F868 = 3.14159265358979311600e+00;
static const double pio2_hi_8025F868 = 1.57079632679489655800e+00;
static const double pio2_lo_8025F868 = 6.12323399573676603587e-17;
static const double pS0_8025F868 = 1.66666666666666657415e-01;
static const double pS1_8025F868 = -3.25565818622400915405e-01;
static const double pS2_8025F868 = 2.01212532134862925881e-01;
static const double pS3_8025F868 = -4.00555345006794114027e-02;
static const double pS4_8025F868 = 7.91534994289814532176e-04;
static const double pS5_8025F868 = 3.47933107596021167570e-05;
static const double qS1_8025F868 = -2.40339491173441421878e+00;
static const double qS2_8025F868 = 2.02094576023350569471e+00;
static const double qS3_8025F868 = -6.88283971605453293030e-01;
static const double qS4_8025F868 = 7.70381505559019352791e-02;

#define HIGH_WORD(value) (FD_HIGH(value))
#define LOW_WORD(value) (FD_LOW_INT(value))

static inline double inline_sqrt_8025F868(double value)
{
    if (value > 0.0) {
        double estimate = __frsqrte(value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        return value * estimate;
    } else if (value == 0) {
        return 0;
    } else if (value) {
        return NAN_VALUE;
    }

    return HUGE_VALUE;
}

double fn_8025F868(double x)
{
    double z;
    double p;
    double q;
    double r;
    double w;
    double s;
    double c;
    double df;
    int hx;
    int ix;

    hx = HIGH_WORD(x);
    ix = hx & 0x7fffffff;
    if (ix >= 0x3ff00000) {
        if (((ix - 0x3ff00000) | LOW_WORD(x)) == 0) {
            if (hx > 0) {
                return 0.0;
            } else {
                return pi_8025F868 + 2.0 * pio2_lo_8025F868;
            }
        }
        return NAN_VALUE;
    }
    if (ix < 0x3fe00000) {
        if (ix <= 0x3c600000) {
            return pio2_hi_8025F868 + pio2_lo_8025F868;
        }
        z = x * x;
        p = z *
            (pS0_8025F868 + z * (pS1_8025F868 + z * (pS2_8025F868 + z * (pS3_8025F868 + z * (pS4_8025F868 + z * pS5_8025F868)))));
        q = one_8025F868 + z * (qS1_8025F868 + z * (qS2_8025F868 + z * (qS3_8025F868 + z * qS4_8025F868)));
        r = p / q;
        return pio2_hi_8025F868 - (x - (pio2_lo_8025F868 - x * r));
    } else if (hx < 0) {
        z = (one_8025F868 + x) * 0.5;
        p = z *
            (pS0_8025F868 + z * (pS1_8025F868 + z * (pS2_8025F868 + z * (pS3_8025F868 + z * (pS4_8025F868 + z * pS5_8025F868)))));
        q = one_8025F868 + z * (qS1_8025F868 + z * (qS2_8025F868 + z * (qS3_8025F868 + z * qS4_8025F868)));
        s = inline_sqrt_8025F868(z);
        r = p / q;
        w = r * s - pio2_lo_8025F868;
        return pi_8025F868 - 2.0 * (s + w);
    } else {
        z = (one_8025F868 - x) * 0.5;
        s = inline_sqrt_8025F868(z);
        df = s;
        LOW_WORD(df) = 0;
        c = (z - df * df) / (s + df);
        p = z *
            (pS0_8025F868 + z * (pS1_8025F868 + z * (pS2_8025F868 + z * (pS3_8025F868 + z * (pS4_8025F868 + z * pS5_8025F868)))));
        q = one_8025F868 + z * (qS1_8025F868 + z * (qS2_8025F868 + z * (qS3_8025F868 + z * qS4_8025F868)));
        r = p / q;
        w = r * s + c;
        return 2.0 * (df + w);
    }
}
#pragma STDC FP_CONTRACT OFF
#undef NAN_VALUE
#undef HUGE_VALUE
#undef HIGH_WORD
#undef LOW_WORD

/* --- 0x8025FB78: __ieee754_atan2 --- */
static const double tiny_8025FB78 = 1.0e-300;
static const double zero_8025FB78 = 0.0;
static const double pi_o_4_8025FB78 = 7.8539816339744827900E-01;
static const double pi_o_2_8025FB78 = 1.5707963267948965580E+00;
static const double pi_8025FB78 = 3.1415926535897931160E+00;
static const double pi_lo_8025FB78 = 1.2246467991473531772E-16;

#define HIGH_WORD(value) (FD_HIGH(value))
#define LOW_WORD(value) (FD_LOW_U(value))

double fn_8025FB78(double y, double x)
{
    double z;
    int k;
    int m;
    int hx;
    int hy;
    int ix;
    int iy;
    unsigned lx;
    unsigned ly;

    hx = HIGH_WORD(x);
    ix = hx & 0x7fffffff;
    lx = LOW_WORD(x);
    hy = HIGH_WORD(y);
    iy = hy & 0x7fffffff;
    ly = LOW_WORD(y);
    if (((ix | ((lx | -lx) >> 31)) > 0x7ff00000)
        || ((iy | ((ly | -ly) >> 31)) > 0x7ff00000)) {
        return x + y;
    }
    if ((hx - 0x3ff00000 | lx) == 0) {
        return fn_80261F6C(y);
    }
    m = ((hy >> 31) & 1) | ((hx >> 30) & 2);

    if ((iy | ly) == 0) {
        switch (m) {
        case 0:
        case 1:
            return y;
        case 2:
            return pi_8025FB78 + tiny_8025FB78;
        case 3:
            return -pi_8025FB78 - tiny_8025FB78;
        }
    }
    if ((ix | lx) == 0) {
        return (hy < 0) ? -pi_o_2_8025FB78 - tiny_8025FB78 : pi_o_2_8025FB78 + tiny_8025FB78;
    }

    if (ix == 0x7ff00000) {
        if (iy == 0x7ff00000) {
            switch (m) {
            case 0:
                return pi_o_4_8025FB78 + tiny_8025FB78;
            case 1:
                return -pi_o_4_8025FB78 - tiny_8025FB78;
            case 2:
                return 3.0 * pi_o_4_8025FB78 + tiny_8025FB78;
            case 3:
                return -3.0 * pi_o_4_8025FB78 - tiny_8025FB78;
            }
        } else {
            switch (m) {
            case 0:
                return zero_8025FB78;
            case 1:
                return -zero_8025FB78;
            case 2:
                return pi_8025FB78 + tiny_8025FB78;
            case 3:
                return -pi_8025FB78 - tiny_8025FB78;
            }
        }
    }
    if (iy == 0x7ff00000) {
        return (hy < 0) ? -pi_o_2_8025FB78 - tiny_8025FB78 : pi_o_2_8025FB78 + tiny_8025FB78;
    }

    k = (iy - ix) >> 20;
    if (k > 60) {
        z = pi_o_2_8025FB78 + 0.5 * pi_lo_8025FB78;
    } else if (hx < 0 && k < -60) {
        z = 0.0;
    } else {
        z = fn_80261F6C(__fabs(y / x));
    }
    switch (m) {
    case 0:
        return z;
    case 1:
        HIGH_WORD(z) ^= 0x80000000;
        return z;
    case 2:
        return pi_8025FB78 - (z - pi_lo_8025FB78);
    default:
        return (z - pi_lo_8025FB78) - pi_8025FB78;
    }
}
#undef HIGH_WORD
#undef LOW_WORD

/* --- 0x80260144: __ieee754_pow --- */
#pragma STDC FP_CONTRACT ON
static inline double fdlibm_fabs_80260144(double value)
{
    return __fabs(value);
}

static inline double fdlibm_sqrt_80260144(double value)
{
    if (value > 0.0) {
        double estimate = __frsqrte(value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        return value * estimate;
    } else if (value == 0) {
        return 0;
    } else if (value) {
        return (*(const float *)&fd_float_nan);
    }

    return (*(const float *)&fd_huge_value);
}




static const double bp_80260144[] = {1.0, 1.5};
static const double dp_h_80260144[] = {0.0, 5.84962487220764160156e-01};
static const double dp_l_80260144[] = {0.0, 1.35003920212974897128e-08};
static const double zero_80260144 = 0.0;
static const double one_80260144 = 1.0;
static const double two_80260144 = 2.0;
static const double two53_80260144 = 9007199254740992.0;
static const double huge_80260144 = 1.0e300;
static const double tiny_80260144 = 1.0e-300;
static const double L1_80260144 = 5.99999999999994648725e-01;
static const double L2_80260144 = 4.28571428578550184252e-01;
static const double L3_80260144 = 3.33333329818377432918e-01;
static const double L4_80260144 = 2.72728123808534006489e-01;
static const double L5_80260144 = 2.30660745775561754067e-01;
static const double L6_80260144 = 2.06975017800338417784e-01;
static const double P1_80260144 = 1.66666666666666019037e-01;
static const double P2_80260144 = -2.77777777770155933842e-03;
static const double P3_80260144 = 6.61375632143793436117e-05;
static const double P4_80260144 = -1.65339022054652515390e-06;
static const double P5_80260144 = 4.13813679705723846039e-08;
static const double lg2_80260144 = 6.93147180559945286227e-01;
static const double lg2_h_80260144 = 6.93147182464599609375e-01;
static const double lg2_l_80260144 = -1.90465429995776804525e-09;
static const double ovt_80260144 = 8.0085662595372944372e-0017;
static const double cp_80260144 = 9.61796693925975554329e-01;
static const double cp_h_80260144 = 9.61796700954437255859e-01;
static const double cp_l_80260144 = -7.02846165095275826516e-09;
static const double ivln2_80260144 = 1.44269504088896338700e+00;
static const double ivln2_h_80260144 = 1.44269502162933349609e+00;
static const double ivln2_l_80260144 = 1.92596299112661746887e-08;

double fn_80260144(double x, double y)
{
    double z;
    double ax;
    double z_h;
    double z_l;
    double p_h;
    double p_l;
    double y1;
    double t1;
    double t2;
    double r;
    double s;
    double t;
    double u;
    double v;
    double w;
    int i;
    int j;
    int k;
    int yisint;
    int n;
    int hx;
    int hy;
    int ix;
    int iy;
    unsigned lx;
    unsigned ly;

    hx = FD_HIGH(x);
    lx = FD_LOW_U(x);
    hy = FD_HIGH(y);
    ly = FD_LOW_U(y);
    ix = hx & 0x7fffffff;
    iy = hy & 0x7fffffff;

    if ((iy | ly) == 0) {
        return one_80260144;
    }
    if (ix > 0x7ff00000 || (ix == 0x7ff00000 && lx != 0)
        || iy > 0x7ff00000 || (iy == 0x7ff00000 && ly != 0)) {
        return x + y;
    }

    yisint = 0;
    if (hx < 0) {
        if (iy >= 0x43400000) {
            yisint = 2;
        } else if (iy >= 0x3ff00000) {
            k = (iy >> 20) - 0x3ff;
            if (k > 20) {
                j = ly >> (52 - k);
                if ((j << (52 - k)) == ly) {
                    yisint = 2 - (j & 1);
                }
            } else if (ly == 0) {
                j = iy >> (20 - k);
                if ((j << (20 - k)) == iy) {
                    yisint = 2 - (j & 1);
                }
            }
        }
    }

    if (ly == 0) {
        if (iy == 0x7ff00000) {
            if (((ix - 0x3ff00000) | lx) == 0) {
                return y - y;
            } else if (ix >= 0x3ff00000) {
                return hy >= 0 ? y : zero_80260144;
            } else {
                return hy < 0 ? -y : zero_80260144;
            }
        }
        if (iy == 0x3ff00000) {
            if (hy < 0) {
                return one_80260144 / x;
            }
            return x;
        }
        if (hy == 0x40000000) {
            return x * x;
        }
        if (hy == 0x3fe00000 && hx >= 0) {
            return fdlibm_sqrt_80260144(x);
        }
    }

    ax = fdlibm_fabs_80260144(x);
    if (lx == 0) {
        if (ix == 0x7ff00000 || ix == 0 || ix == 0x3ff00000) {
            z = ax;
            if (hy < 0) {
                z = one_80260144 / z;
            }
            if (hx < 0) {
                if (((ix - 0x3ff00000) | yisint) == 0) {
                    z = (z - z) / (z - z);
                } else if (yisint == 1) {
                    z = -z;
                }
            }
            return z;
        }
    }

    if ((((hx >> 31) + 1) | yisint) == 0) {
        msl_errno = 0x21;
        return (*(const float *)&fd_float_nan);
    }

    if (iy > 0x41e00000) {
        if (iy > 0x43f00000) {
            if (ix <= 0x3fefffff) {
                return hy < 0 ? huge_80260144 * huge_80260144 : tiny_80260144 * tiny_80260144;
            }
            if (ix >= 0x3ff00000) {
                return hy > 0 ? huge_80260144 * huge_80260144 : tiny_80260144 * tiny_80260144;
            }
        }
        if (ix < 0x3fefffff) {
            return hy < 0 ? huge_80260144 * huge_80260144 : tiny_80260144 * tiny_80260144;
        }
        if (ix > 0x3ff00000) {
            return hy > 0 ? huge_80260144 * huge_80260144 : tiny_80260144 * tiny_80260144;
        }
        t = x - 1;
        w = (t * t) * (0.5 - t * (0.3333333333333333333333 - t * 0.25));
        u = ivln2_h_80260144 * t;
        v = t * ivln2_l_80260144 - w * ivln2_80260144;
        t1 = u + v;
        FD_LOW_U(t1) = 0;
        t2 = v - (t1 - u);
    } else {
        double s2;
        double s_h;
        double s_l;
        double t_h;
        double t_l;

        n = 0;
        if (ix < 0x00100000) {
            ax *= two53_80260144;
            n -= 53;
            ix = FD_HIGH(ax);
        }
        n += (ix >> 20) - 0x3ff;
        j = ix & 0x000fffff;
        ix = j | 0x3ff00000;
        if (j <= 0x3988E) {
            k = 0;
        } else if (j < 0xBB67A) {
            k = 1;
        } else {
            k = 0;
            n += 1;
            ix -= 0x00100000;
        }
        FD_HIGH(ax) = ix;

        u = ax - bp_80260144[k];
        v = one_80260144 / (ax + bp_80260144[k]);
        s = u * v;
        s_h = s;
        FD_LOW_U(s_h) = 0;
        t_h = zero_80260144;
        FD_HIGH(t_h) =
            ((ix >> 1) | 0x20000000) + 0x00080000 + (k << 18);
        t_l = ax - (t_h - bp_80260144[k]);
        s_l = v * ((u - s_h * t_h) - s_h * t_l);
        s2 = s * s;
        r = s2 * s2
            * (L1_80260144 + s2 * (L2_80260144 + s2 * (L3_80260144 + s2 * (L4_80260144 + s2 * (L5_80260144 + s2 * L6_80260144)))));
        r += s_l * (s_h + s);
        s2 = s_h * s_h;
        t_h = 3.0 + s2 + r;
        FD_LOW_U(t_h) = 0;
        t_l = r - ((t_h - 3.0) - s2);
        u = s_h * t_h;
        v = s_l * t_h + t_l * s;
        p_h = u + v;
        FD_LOW_U(p_h) = 0;
        p_l = v - (p_h - u);
        z_h = cp_h_80260144 * p_h;
        z_l = cp_l_80260144 * p_h + p_l * cp_80260144 + dp_l_80260144[k];
        t = (double)n;
        t1 = ((z_h + z_l) + dp_h_80260144[k]) + t;
        FD_LOW_U(t1) = 0;
        t2 = z_l - (((t1 - t) - dp_h_80260144[k]) - z_h);
    }

    s = one_80260144;
    if ((((hx >> 31) + 1) | (yisint - 1)) == 0) {
        s = -one_80260144;
    }

    y1 = y;
    FD_LOW_U(y1) = 0;
    p_l = (y - y1) * t1 + y * t2;
    p_h = y1 * t1;
    z = p_l + p_h;
    j = FD_HIGH(z);
    i = FD_LOW_U(z);
    if (j >= 0x40900000) {
        if (((j - 0x40900000) | i) != 0) {
            return s * huge_80260144 * huge_80260144;
        } else if (p_l + ovt_80260144 > z - p_h) {
            return s * huge_80260144 * huge_80260144;
        }
    } else if ((j & 0x7fffffff) >= 0x4090cc00) {
        if (((j - 0xc090cc00) | i) != 0) {
            return s * tiny_80260144 * tiny_80260144;
        } else if (p_l <= z - p_h) {
            return s * tiny_80260144 * tiny_80260144;
        }
    }

    i = j & 0x7fffffff;
    k = (i >> 20) - 0x3ff;
    n = 0;
    if (i > 0x3fe00000) {
        n = j + (0x00100000 >> (k + 1));
        k = ((n & 0x7fffffff) >> 20) - 0x3ff;
        t = zero_80260144;
        FD_HIGH(t) = n & ~(0x000fffff >> k);
        n = ((n & 0x000fffff) | 0x00100000) >> (20 - k);
        if (j < 0) {
            n = -n;
        }
        p_h -= t;
    }
    t = p_l + p_h;
    FD_LOW_U(t) = 0;
    u = t * lg2_h_80260144;
    v = (p_l - (t - p_h)) * lg2_80260144 + t * lg2_l_80260144;
    z = u + v;
    w = v - (z - u);
    t = z * z;
    t1 = z - t * (P1_80260144 + t * (P2_80260144 + t * (P3_80260144 + t * (P4_80260144 + t * P5_80260144))));
    r = (z * t1) / (t1 - two_80260144) - (w + z * w);
    z = one_80260144 - (r - z);
    j = FD_HIGH(z);
    j += n << 20;
    if ((j >> 20) <= 0) {
        z = fn_80262580(z, n);
    } else {
        FD_HIGH(z) += n << 20;
    }
    return s * z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802609D0: __ieee754_rem_pio2 --- */
static inline double fabs_802609D0(double value)
{
    return __fabs(value);
}

#define HIGH_WORD(value) (FD_HIGH(value))
#define LOW_WORD(value) (FD_LOW_U(value))

static const int two_over_pi_802609D0[] = {
    0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62,
    0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7, 0x246E3A,
    0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129,
    0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C, 0x7026B4, 0x5F7E41,
    0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8,
    0x97FFDE, 0x05980F, 0xEF2F11, 0x8B5A0A, 0x6D1F6D, 0x367ECF,
    0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5,
    0xF17B3D, 0x0739F7, 0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08,
    0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3,
    0x91615E, 0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880,
    0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B,
};

static const int npio2_hw_802609D0[] = {
    0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C,
    0x4025FDBB, 0x402921FB, 0x402C463A, 0x402F6A7A, 0x4031475C, 0x4032D97C,
    0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB, 0x403AB41B, 0x403C463A,
    0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x4041475C, 0x4042106C, 0x4042D97C,
    0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB,
    0x404858EB, 0x404921FB,
};

static const double zero_802609D0 = 0.00000000000000000000e+00;
static const double half_802609D0 = 5.00000000000000000000e-01;
static const double two24_802609D0 = 1.67772160000000000000e+07;
static const double invpio2_802609D0 = 6.36619772367581382433e-01;
static const double pio2_1_802609D0 = 1.57079632673412561417e+00;
static const double pio2_1t_802609D0 = 6.07710050650619224932e-11;
static const double pio2_2_802609D0 = 6.07710050630396597660e-11;
static const double pio2_2t_802609D0 = 2.02226624879595063154e-21;
static const double pio2_3_802609D0 = 2.02226624871116645580e-21;
static const double pio2_3t_802609D0 = 8.47842766036889956997e-32;

#pragma STDC FP_CONTRACT ON
int fn_802609D0(double x, double *y)
{
    double z;
    double w;
    double t;
    double r;
    double fn;
    double tx[3];
    int e0;
    int i;
    int j;
    int nx;
    int n;
    int ix;
    int hx;

    hx = HIGH_WORD(x);
    ix = hx & 0x7fffffff;
    if (ix <= 0x3fe921fb) {
        y[0] = x;
        y[1] = 0;
        return 0;
    }
    if (ix < 0x4002d97c) {
        if (hx > 0) {
            z = x - pio2_1_802609D0;
            if (ix != 0x3ff921fb) {
                y[0] = z - pio2_1t_802609D0;
                y[1] = (z - y[0]) - pio2_1t_802609D0;
            } else {
                z -= pio2_2_802609D0;
                y[0] = z - pio2_2t_802609D0;
                y[1] = (z - y[0]) - pio2_2t_802609D0;
            }
            return 1;
        } else {
            z = x + pio2_1_802609D0;
            if (ix != 0x3ff921fb) {
                y[0] = z + pio2_1t_802609D0;
                y[1] = (z - y[0]) + pio2_1t_802609D0;
            } else {
                z += pio2_2_802609D0;
                y[0] = z + pio2_2t_802609D0;
                y[1] = (z - y[0]) + pio2_2t_802609D0;
            }
            return -1;
        }
    }
    if (ix <= 0x413921fb) {
        t = fabs_802609D0(x);
        n = (int)(t * invpio2_802609D0 + half_802609D0);
        fn = (double)n;
        r = t - fn * pio2_1_802609D0;
        w = fn * pio2_1t_802609D0;
        if (n < 32 && ix != npio2_hw_802609D0[n - 1]) {
            y[0] = r - w;
        } else {
            j = ix >> 20;
            y[0] = r - w;
            i = j - ((HIGH_WORD(y[0]) >> 20) & 0x7ff);
            if (i > 16) {
                t = r;
                w = fn * pio2_2_802609D0;
                r = t - w;
                w = fn * pio2_2t_802609D0 - ((t - r) - w);
                y[0] = r - w;
                i = j - ((HIGH_WORD(y[0]) >> 20) & 0x7ff);
                if (i > 49) {
                    t = r;
                    w = fn * pio2_3_802609D0;
                    r = t - w;
                    w = fn * pio2_3t_802609D0 - ((t - r) - w);
                    y[0] = r - w;
                }
            }
        }
        y[1] = (r - y[0]) - w;
        if (hx < 0) {
            y[0] = -y[0];
            y[1] = -y[1];
            return -n;
        }
        return n;
    }

    if (ix >= 0x7ff00000) {
        y[0] = y[1] = x - x;
        return 0;
    }
    LOW_WORD(z) = LOW_WORD(x);
    e0 = (ix >> 20) - 1046;
    HIGH_WORD(z) = ix - (e0 << 20);
    for (i = 0; i < 2; i++) {
        tx[i] = (double)(int)z;
        z = (z - tx[i]) * two24_802609D0;
    }
    tx[2] = z;
    nx = 3;
    while (tx[nx - 1] == zero_802609D0) {
        nx--;
    }
    n = fn_80260E64(tx, y, e0, nx, 2, two_over_pi_802609D0);
    if (hx < 0) {
        y[0] = -y[0];
        y[1] = -y[1];
        return -n;
    }
    return n;
}
#pragma STDC FP_CONTRACT OFF
#undef HIGH_WORD
#undef LOW_WORD

/* --- 0x80260D70: __kernel_cos --- */
#pragma STDC FP_CONTRACT ON
double fn_80260D70(double x, double y) {
    double a;
    double hz;
    double z;
    double r;
    double qx;
    int ix = (FD_HIGH(x)) & 0x7FFFFFFF;

    if (ix < 0x3E400000) {
        if ((int)x == 0) {
            return 1.0;
        }
    }

    z = x * x;
    r = z * (0.0416666666666666 + z * (-0.001388888888887411 + z * (2.480158728947673e-05 + z * (-2.7557314351390663e-07 + z * (2.087572321298175e-09 + -1.1359647557788195e-11 * z)))));

    if (ix < 0x3FD33333) {
        return 1.0 - (0.5 * z - (z * r - x * y));
    }

    if (ix > 0x3FE90000) {
        qx = 0.28125;
    } else {
        FD_HIGH(qx) = ix - 0x200000;
        FD_LOW_INT(qx) = 0;
    }

    hz = 0.5 * z - qx;
    a = 1.0 - qx;
    return a - (hz - (z * r - x * y));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80260E64: __kernel_rem_pio2 --- */
#pragma STDC FP_CONTRACT ON
static const int lbl_802DA760_80260E64[] = {2, 3, 4, 6};

static const double lbl_802DA770_80260E64[] = {
    1.57079625129699707031e+00,
    7.54978941586159635335e-08,
    5.39030252995776476554e-15,
    3.28200341580791294123e-22,
    1.27065575308067607349e-29,
    1.22933308981111328932e-36,
    2.73370053816464559624e-44,
    2.16741683877804819444e-51,
};

static const double zero_80260E64 = 0.0;
static const double one_80260E64 = 1.0;
static const double two24_80260E64 = 1.67772160000000000000e+07;
static const double twon24_80260E64 = 5.96046447753906250000e-08;

int fn_80260E64(
    double *x,
    double *y,
    int e0,
    int nx,
    int prec,
    const int *ipio2)
{
    int jz;
    int jx;
    int jv;
    int jp;
    int jk;
    int carry;
    int n;
    int iq[20];
    int i;
    int j;
    int k;
    int m;
    int q0;
    int ih;
    double z;
    double fw;
    double f[20];
    double fq[20];
    double q[20];

    jk = lbl_802DA760_80260E64[prec];
    jp = jk;

    jx = nx - 1;
    jv = (e0 - 3) / 24;
    if (jv < 0) {
        jv = 0;
    }
    q0 = e0 - 24 * (jv + 1);

    j = jv - jx;
    m = jx + jk;
    for (i = 0; i <= m; i++, j++) {
        f[i] = j < 0 ? zero_80260E64 : (double)ipio2[j];
    }

    for (i = 0; i <= jk; i++) {
        for (j = 0, fw = 0.0; j <= jx; j++) {
            fw += x[j] * f[jx + i - j];
        }
        q[i] = fw;
    }

    jz = jk;
recompute:
    for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
        fw = (double)(int)(twon24_80260E64 * z);
        iq[i] = (int)(z - two24_80260E64 * fw);
        z = q[j - 1] + fw;
    }

    z = fn_80262580(z, q0);
    z -= 8.0 * fn_802623AC(z * 0.125);
    n = (int)z;
    z -= (double)n;
    ih = 0;
    if (q0 > 0) {
        i = iq[jz - 1] >> (24 - q0);
        n += i;
        iq[jz - 1] -= i << (24 - q0);
        ih = iq[jz - 1] >> (23 - q0);
    } else if (q0 == 0) {
        ih = iq[jz - 1] >> 23;
    } else if (z >= 0.5) {
        ih = 2;
    }

    if (ih > 0) {
        n += 1;
        carry = 0;
        for (i = 0; i < jz; i++) {
            j = iq[i];
            if (carry == 0) {
                if (j != 0) {
                    carry = 1;
                    iq[i] = 0x1000000 - j;
                }
            } else {
                iq[i] = 0xffffff - j;
            }
        }
        if (q0 > 0) {
            switch (q0) {
            case 1:
                iq[jz - 1] &= 0x7fffff;
                break;
            case 2:
                iq[jz - 1] &= 0x3fffff;
                break;
            }
        }
        if (ih == 2) {
            z = one_80260E64 - z;
            if (carry != 0) {
                z -= fn_80262580(one_80260E64, q0);
            }
        }
    }

    if (z == zero_80260E64) {
        j = 0;
        for (i = jz - 1; i >= jk; i--) {
            j |= iq[i];
        }
        if (j == 0) {
            for (k = 1; iq[jk - k] == 0; k++) {
            }
            for (i = jz + 1; i <= jz + k; i++) {
                f[jx + i] = (double)ipio2[jv + i];
                for (j = 0, fw = 0.0; j <= jx; j++) {
                    fw += x[j] * f[jx + i - j];
                }
                q[i] = fw;
            }
            jz += k;
            goto recompute;
        }
    }

    if (z == 0.0) {
        jz -= 1;
        q0 -= 24;
        while (iq[jz] == 0) {
            jz--;
            q0 -= 24;
        }
    } else {
        z = fn_80262580(z, -q0);
        if (z >= two24_80260E64) {
            fw = (double)(int)(twon24_80260E64 * z);
            iq[jz] = (int)(z - two24_80260E64 * fw);
            jz += 1;
            q0 += 24;
            iq[jz] = (int)fw;
        } else {
            iq[jz] = (int)z;
        }
    }

    fw = fn_80262580(one_80260E64, q0);
    for (i = jz; i >= 0; i--) {
        q[i] = fw * (double)iq[i];
        fw *= twon24_80260E64;
    }

    for (i = jz; i >= 0; i--) {
        for (fw = 0.0, k = 0; k <= jp && k <= jz - i; k++) {
            fw += lbl_802DA770_80260E64[k] * q[i + k];
        }
        fq[jz - i] = fw;
    }

    switch (prec) {
    case 0:
        fw = 0.0;
        for (i = jz; i >= 0; i--) {
            fw += fq[i];
        }
        y[0] = ih == 0 ? fw : -fw;
        break;
    case 1:
    case 2:
        fw = 0.0;
        for (i = jz; i >= 0; i--) {
            fw += fq[i];
        }
        y[0] = ih == 0 ? fw : -fw;
        fw = fq[0] - fw;
        for (i = 1; i <= jz; i++) {
            fw += fq[i];
        }
        y[1] = ih == 0 ? fw : -fw;
        break;
    case 3:
        for (i = jz; i > 0; i--) {
            fw = fq[i - 1] + fq[i];
            fq[i] += fq[i - 1] - fw;
            fq[i - 1] = fw;
        }
        for (i = jz; i > 1; i--) {
            fw = fq[i - 1] + fq[i];
            fq[i] += fq[i - 1] - fw;
            fq[i - 1] = fw;
        }
        for (fw = 0.0, i = jz; i >= 2; i--) {
            fw += fq[i];
        }
        if (ih == 0) {
            y[0] = fq[0];
            y[1] = fq[1];
            y[2] = fw;
        } else {
            y[0] = -fq[0];
            y[1] = -fq[1];
            y[2] = -fw;
        }
    }
    return n & 7;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80261CB8: __kernel_sin --- */
#pragma STDC FP_CONTRACT ON
double fn_80261CB8(double x, double y, int iy) {
    double z;
    double r;
    double v;
    int ix = (FD_HIGH(x)) & 0x7FFFFFFF;

    if (ix < 0x3E400000) {
        if ((int)x == 0) {
            return x;
        }
    }

    z = x * x;
    v = z * x;
    r = 0.00833333333332249 + z * (-0.0001984126982985795 + z * (2.7557313707070068e-06 + z * (-2.5050760253406863e-08 + 1.58969099521155e-10 * z)));

    if (iy == 0) {
        return x + v * (-0.16666666666666632 + z * r);
    }

    return x - ((z * (0.5 * y - v * r) - y) - -0.16666666666666632 * v);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80261D58: __kernel_tan --- */
#pragma STDC FP_CONTRACT ON
double fn_80261D58(double x, double y, int iy) {
    double z;
    double r;
    double v;
    double w;
    double s;
    int ix;
    int hx;

    hx = FD_HIGH(x);
    ix = hx & 0x7FFFFFFF;

    if (ix < 0x3E300000) {
        if ((int)x == 0) {
            if (((ix | FD_LOW_INT(x)) | (iy + 1)) == 0) {
                double absolute = __fabs(x);
                return 1.0 / absolute;
            }

            return iy == 1 ? x : -1.0 / x;
        }
    }

    if (ix >= 0x3FE59428) {
        if (hx < 0) {
            x = -x;
            y = -y;
        }

        z = 0.7853981633974483 - x;
        w = 3.061616997868383e-17 - y;
        x = z + w;
        y = 0.0;
    }

    z = x * x;
    w = z * z;
    r = tan_table[1] + w * (tan_table[3] + w * (tan_table[5] + w * (tan_table[7] + w * (tan_table[9] + w * tan_table[11]))));
    v = z * (tan_table[2] + w * (tan_table[4] + w * (tan_table[6] + w * (tan_table[8] + w * (tan_table[10] + w * tan_table[12])))));
    s = z * x;
    r = y + z * (s * (r + v) + y);
    r += tan_table[0] * s;
    w = x + r;

    if (ix >= 0x3FE59428) {
        v = (double)iy;
        return (1 - ((hx >> 30) & 2)) * (v - 2.0 * (x - (w * w / (w + v) - r)));
    }

    if (iy == 1) {
        return w;
    }

    {
        double a;
        double t;

        z = w;
        FD_LOW_INT(z) = 0;
        v = r - (z - x);
        t = a = -1.0 / w;
        FD_LOW_INT(t) = 0;
        s = 1.0 + t * z;
        return t + a * (s + t * v);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80261F6C: atan --- */
#pragma STDC FP_CONTRACT ON
double fn_80261F6C(double x) {
    const double *table = atan_table;
    double w;
    double s1;
    double s2;
    double z;
    int ix;
    int hx;
    int id;

    hx = FD_HIGH(x);
    ix = hx & 0x7FFFFFFF;

    if (ix >= 0x44100000) {
        if (ix > 0x7FF00000 || (ix == 0x7FF00000 && FD_LOW_INT(x) != 0)) {
            return x + x;
        }

        if (hx > 0) {
            return table[3] + table[7];
        }

        return -table[3] - table[7];
    }

    if (ix < 0x3FDC0000) {
        if (ix < 0x3E200000) {
            if (1e+300 + x > 1.0) {
                return x;
            }
        }

        id = -1;
    } else {
        x = __fabs(x);

        if (ix < 0x3FF30000) {
            if (ix < 0x3FE60000) {
                id = 0;
                x = (2.0 * x - 1.0) / (2.0 + x);
            } else {
                id = 1;
                x = (x - 1.0) / (1.0 + x);
            }
        } else if (ix < 0x40038000) {
            id = 2;
            x = (x - 1.5) / (1.0 + 1.5 * x);
        } else {
            id = 3;
            x = -1.0 / x;
        }
    }

    z = x * x;
    w = z * z;
    s1 = z * (table[8] + w * (table[10] + w * (table[12] + w * (table[14] + w * (table[16] + w * table[18])))));
    s2 = w * (table[9] + w * (table[11] + w * (table[13] + w * (table[15] + w * table[17]))));

    if (id < 0) {
        return x - x * (s1 + s2);
    }

    {
        const double *entry = table + id;
        z = entry[0] - ((x * (s1 + s2) - entry[4]) - x);
    }
    return hx < 0 ? -z : z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802622B0: copysign --- */
double fn_802622B0(double magnitude, double sign) {
    FD_HIGH(magnitude) = (FD_HIGH(magnitude) & 0x7FFFFFFF) | (FD_HIGH(sign) & 0x80000000);
    return magnitude;
}

/* --- 0x802622D8: cos --- */
/*
 * cos (MSL's w_ wrapper; the bridge forwarded it to the host's cos before).
 * Game: every caller of the game's cos.
 * In: x in radians.
 * Out: fdlibm's cos(x), as retail computes it.
 * Side effects: none.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_802622D8(double x) {
    double y[2];
    int n;
    int ix;

    ix = FD_HIGH(x);
    ix &= 0x7FFFFFFF;

    if (ix <= 0x3FE921FB) {
        return fn_80260D70(x, 0.0);
    } else if (ix >= 0x7FF00000) {
        return x - x;
    } else {
        n = fn_802609D0(x, y);

        switch (n & 3) {
        case 0:
            return fn_80260D70(y[0], y[1]);
        case 1:
            return -fn_80261CB8(y[0], y[1], 1);
        case 2:
            return -fn_80260D70(y[0], y[1]);
        default:
            return fn_80261CB8(y[0], y[1], 1);
        }
    }
}

/* --- 0x80262580: scalbn --- */
static inline int classify_double_80262580(double value) {
    switch ((FD_HIGH(value)) & 0x7FF00000) {
    case 0x7FF00000:
        if (((FD_HIGH(value)) & 0xFFFFF) || (FD_LOW_INT(value) & 0xFFFFFFFF)) {
            return 1;
        }

        return 2;
    case 0:
        if (((FD_HIGH(value)) & 0xFFFFF) || (FD_LOW_INT(value) & 0xFFFFFFFF)) {
            return 5;
        }

        return 3;
    }

    return 4;
}

double fn_80262580(double value, int scale) {
    int exponent;
    int high;
    int low;

    if (!(classify_double_80262580(value) > 2) || 0.0 == value) {
        return value;
    }

    high = FD_HIGH(value);
    low = FD_LOW_INT(value);
    exponent = (high & 0x7FF00000) >> 20;

    if (exponent == 0) {
        if ((low | (high & 0x7FFFFFFF)) == 0) {
            return value;
        }

        value *= 1.8014398509481984e+16;
        high = FD_HIGH(value);
        exponent = ((high & 0x7FF00000) >> 20) - 54;

        if (scale < -50000) {
            return 1e-300 * value;
        }
    }

    if (exponent == 0x7FF) {
        return value + value;
    }

    exponent += scale;

    if (exponent > 0x7FE) {
        return 1e+300 * fn_802622B0(1e+300, value);
    }

    if (exponent > 0) {
        FD_HIGH(value) = (high & 0x800FFFFF) | (exponent << 20);
        return value;
    }

    if (exponent <= -54) {
        if (scale > 50000) {
            return 1e+300 * fn_802622B0(1e+300, value);
        }

        return 1e-300 * fn_802622B0(1e-300, value);
    }

    exponent += 54;
    FD_HIGH(value) = (high & 0x800FFFFF) | (exponent << 20);
    return 5.551115123125783e-17 * value;
}

/* --- 0x80262840: sin --- */
/*
 * sin (MSL's w_ wrapper; the bridge forwarded it to the host's sin before).
 * Game: every caller of the game's sin.
 * In: x in radians.
 * Out: fdlibm's sin(x), as retail computes it.
 * Side effects: none.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_80262840(double x) {
    double y[2];
    int n;
    int ix;

    ix = FD_HIGH(x);
    ix &= 0x7FFFFFFF;

    if (ix <= 0x3FE921FB) {
        return fn_80261CB8(x, 0.0, 0);
    } else if (ix >= 0x7FF00000) {
        return x - x;
    } else {
        n = fn_802609D0(x, y);

        switch (n & 3) {
        case 0:
            return fn_80261CB8(y[0], y[1], 1);
        case 1:
            return fn_80260D70(y[0], y[1]);
        case 2:
            return -fn_80261CB8(y[0], y[1], 1);
        default:
            return -fn_80260D70(y[0], y[1]);
        }
    }
}

/* --- 0x80262918: tan --- */
/*
 * tan (MSL's w_ wrapper; the bridge forwarded it to the host's tan before).
 * Game: every caller of the game's tan.
 * In: x in radians.
 * Out: fdlibm's tan(x), as retail computes it.
 * Side effects: none.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_80262918(double x) {
    double y[2];
    int n;
    int ix;

    ix = FD_HIGH(x);
    ix &= 0x7FFFFFFF;

    if (ix <= 0x3FE921FB) {
        return fn_80261D58(x, 0.0, 1);
    } else if (ix >= 0x7FF00000) {
        return x - x;
    } else {
        n = fn_802609D0(x, y);
        return fn_80261D58(y[0], y[1], 1 - ((n & 1) << 1));
    }
}

/* --- 0x80262990: acos --- */
/*
 * acos (MSL's w_ wrapper; the bridge forwarded it to the host's acos before).
 * Game: every caller of the game's acos.
 * In: value in [-1, 1].
 * Out: fdlibm's acos in [0, pi]; a NaN (float_nan's bits) outside [-1, 1].
 * Side effects: none.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_80262990(double value) {
    return fn_8025F868(value);
}

/* --- 0x802629B0: atan2 --- */
/*
 * atan2 (MSL's w_ wrapper; the bridge forwarded it to the host's atan2 before).
 * Game: every caller of the game's atan2.
 * In: y, then x.
 * Out: fdlibm's atan2(y, x) in [-pi, pi]; callers turn it into a facing (* 10430.381).
 * Side effects: none.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_802629B0(double y, double x) {
    return fn_8025FB78(y, x);
}

/* --- 0x802629F0: pow --- */
/*
 * pow (MSL's w_ wrapper; the bridge forwarded it to the host's pow before).
 * Game: every caller of the game's pow.
 * In: x, then y.
 * Out: fdlibm's pow(x, y); sets msl_errno to EDOM for a negative x to a non-integer y.
 * Side effects: msl_errno on a domain error.
 * Confirmed: the decomp's matching source; the same bits on the Mac and in the Vita emulator.
 */
double fn_802629F0(double base, double exponent) {
    return fn_80260144(base, exponent);
}

/* --- 0x80262A10: sinf --- */

/*
 * sinf (MSL's float wrapper of sin).
 * Game: PSMTXRotRad, PSMTXRotAxisRad and C_QUATSlerp (src/sdk/mtx_trig.c).
 * In: x in radians.
 * Out: fdlibm's sin of x, rounded to a float.
 * Side effects: none.
 * Confirmed: the decomp's fn_80262A10.c.
 */
float fn_80262A10(float value) {
    return fn_80262840(value);
}

/* --- 0x80262A34: cosf --- */

/*
 * cosf (MSL's float wrapper of cos).
 * Game: PSMTXRotRad and PSMTXRotAxisRad (src/sdk/mtx_trig.c).
 * In: x in radians.
 * Out: fdlibm's cos of x, rounded to a float.
 * Side effects: none.
 * Confirmed: the decomp's fn_80262A34.c.
 */
float fn_80262A34(float value) {
    return fn_802622D8(value);
}

/* --- 0x80262A58: acosf --- */

/*
 * acosf (MSL's float wrapper of acos).
 * Game: C_QUATSlerp (src/sdk/mtx_trig.c).
 * In: value in [-1, 1].
 * Out: fdlibm's acos of value, rounded to a float.
 * Side effects: none.
 * Confirmed: the decomp's fn_80262A58.c.
 */
float fn_80262A58(float value) {
    return fn_80262990(value);
}
