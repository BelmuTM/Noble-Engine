float fresnelSchlick(float cosTheta, float F0) {
    return saturate(F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0));
}

float distribution_GGX(float cosThetaSq, float alphaSq) {
    float denom = cosThetaSq * (alphaSq - 1.0) + 1.0;
    return alphaSq * RCP_PI / (denom * denom);
}

float lambda_Smith(float cosTheta, float alphaSq) {
    float cosThetaSq = cosTheta * cosTheta;
    return (-1.0 + sqrt(1.0 + alphaSq * (1.0 - cosThetaSq) / cosThetaSq)) * 0.5;
}

float smithG_GGX(float cosTheta, float alphaSq) {
    float cosThetaSq = cosTheta * cosTheta;
    return 1.0 / maxEps(cosTheta + sqrt(alphaSq + cosThetaSq - alphaSq * cosThetaSq));
}

float G1_Smith_GGX(float cosTheta, float alphaSq) {
    return 1.0 / (1.0 + lambda_Smith(cosTheta, alphaSq));
}

float G2_Smith_Height_Correlated(float NdotV, float NdotL, float alphaSq) {
    float lambdaV = lambda_Smith(NdotV, alphaSq);
    float lambdaL = lambda_Smith(NdotL, alphaSq);
    return 1.0 / (1.0 + lambdaV + lambdaL);
}

float G2_Smith_Separable(float NdotV, float NdotL, float alphaSq) {
    return smithG_GGX(NdotV, alphaSq) * smithG_GGX(NdotL, alphaSq);
}

float NdotHSquared(
    float angularRadius,
    float NdotL,
    float NdotV,
    float VdotL,
    out float newNdotL,
    out float newVdotL
) {

    float radiusCos = cos(angularRadius), radiusTan = tan(angularRadius);

    float RdotL = 2.0 * NdotL * NdotV - VdotL;

    if (RdotL >= radiusCos) {
        newNdotL = 2.0 * NdotV - NdotV;
        newVdotL = 2.0 * NdotV * NdotV - 1.0;
        return 1.0;
    }

    float rOverLengthT = radiusCos * radiusTan * rsqrt(1.0 - RdotL * RdotL);
    float NdotTr       = rOverLengthT * (NdotV - RdotL * NdotL);
    float VdotTr       = rOverLengthT * (2.0 * NdotV * NdotV - 1.0 - RdotL * VdotL);

    float triple = sqrt(saturate(1.0 - NdotL * NdotL - NdotV * NdotV - VdotL * VdotL + 2.0 * NdotL * NdotV * VdotL));

    float NdotBr   = rOverLengthT * triple, VdotBr = rOverLengthT * (2.0 * triple * NdotV);
    float NdotLVTr = NdotL * radiusCos + NdotV + NdotTr, VdotLVTr = VdotL * radiusCos + 1.0 + VdotTr;
    float p        = NdotBr * VdotLVTr, q = NdotLVTr * VdotLVTr, s = VdotBr * NdotLVTr;
    float xNum     = q * (-0.5 * p + 0.25 * VdotBr * NdotLVTr);
    float xDenom   = p * p + s * ((s - 2.0 * p)) + NdotLVTr * ((NdotL * radiusCos + NdotV) * VdotLVTr * VdotLVTr + q * (-0.5 * (VdotLVTr + VdotL * radiusCos) - 0.5));
    float twoX1    = 2.0 * xNum / (xDenom * xDenom + xNum * xNum);
    float sinTheta = twoX1 * xDenom;
    float cosTheta = 1.0 - twoX1 * xNum;

    NdotTr = cosTheta * NdotTr + sinTheta * NdotBr;
    VdotTr = cosTheta * VdotTr + sinTheta * VdotBr;

    newNdotL = NdotL * radiusCos + NdotTr;
    newVdotL = VdotL * radiusCos + VdotTr;

    float NdotH = NdotV + newNdotL;
    float HdotH = 2.0 * newVdotL + 2.0;

    return saturate(NdotH * NdotH / HdotH);
}

float computeSpecular(
    float3 viewDirection,
    float3 lightDirection,
    float3 normal,
    float  alpha,
    float  F0
) {

    float NdotL = dot(normal, lightDirection);

    if (NdotL <= 0.0) {
        return 0.0;
    }

    float alphaSq = maxEps(alpha * alpha);

    float NdotV = dot(normal       , viewDirection);
    float VdotL = dot(viewDirection, lightDirection);

    float NdotHSq = NdotHSquared(0.01, NdotL, NdotV, VdotL, NdotL, VdotL);
    float VdotH   = (VdotL + 1.0) * rsqrt(2.0 * VdotL + 2.0);

    NdotV = abs(NdotV);

    float D  = distribution_GGX(NdotHSq, alphaSq);
    float F  = fresnelSchlick(VdotH, F0);
    float G2 = G2_Smith_Height_Correlated(NdotV, NdotL, alphaSq);

    return NdotL * D * F * G2 / maxEps(4.0 * NdotL * NdotV);
}
