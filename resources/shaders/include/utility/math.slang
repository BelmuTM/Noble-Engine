static const float EPS = 1e-3;

static const float PI      = radians(180.0);
static const float HALF_PI = PI * 0.5;
static const float RCP_PI  = 1.0 / PI;
static const float TAU     = PI * 2.0;
static const float RCP_TAU = 1.0 / TAU;

float maxEps(float x) { return max(EPS, x); }

float  max0(float  x) { return max(0.0, x);         }
float2 max0(float2 x) { return max(float2(0.0), x); }
float3 max0(float3 x) { return max(float3(0.0), x); }
float4 max0(float4 x) { return max(float4(0.0), x); }

float minOf(float2 x) { return min(x.x, x.y);                     }
float minOf(float3 x) { return min(x.x, min(x.y, x.z));           }
float minOf(float4 x) { return min(min(x.x, x.y), min(x.z, x.w)); }

float maxOf(float2 x) { return max(x.x, x.y);                     }
float maxOf(float3 x) { return max(x.x, max(x.y, x.z));           }
float maxOf(float4 x) { return max(max(x.x, x.y), max(x.z, x.w)); }

float quinticStep(float edge0, float edge1, float x) {
    x = saturate((x - edge0) / (edge1 - edge0));
    return x * x * x * (x * (x * 6.0 - 15.0) + 10.0);
}

float3 generateUnitVector(float2 xi) {
    xi.x *= TAU; xi.y = 2.0 * xi.y - 1.0;
    return float3(float2(sin(xi.x), cos(xi.x)) * sqrt(1.0 - xi.y * xi.y), xi.y);
}

float3 generateCosineVector(float3 vector, float2 xi) {
    return normalize(vector + generateUnitVector(xi));
}
