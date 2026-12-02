#pragma once
#include "application.h"
#include "fxd.h"

internal void fxd_RasterizeTriSSE(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, float *_AttrC
){
	//Based on https://fgiesen.wordpress.com/2013/02/08/triangle-rasterization-in-practice/
	//Input is Y-Down Counter-Clockwise tri. But the math is for Y-Up coordinate systems
	//Change the orientation by swapping the order of the second and third vertex
	//Then process this as a Y-Up Counter-Clockwise try
	fxd_24_8 AX = _AX; fxd_24_8 AY = _AY;
	fxd_24_8 BX = _CX; fxd_24_8 BY = _CY;
	fxd_24_8 CX = _BX; fxd_24_8 CY = _BY;

	float *AttrA = _AttrA;
	float *AttrB = _AttrC;
	float *AttrC = _AttrB;

	__m128 AttrAV[4], AttrBV[4], AttrCV[4];
	AttrAV[0] = _mm_set_ps1(AttrA[0]);
	AttrAV[1] = _mm_set_ps1(AttrA[1]);
	AttrAV[2] = _mm_set_ps1(AttrA[2]);
	AttrAV[3] = _mm_set_ps1(AttrA[3]);


	AttrBV[0] = _mm_set_ps1(AttrB[0]);
	AttrBV[1] = _mm_set_ps1(AttrB[1]);
	AttrBV[2] = _mm_set_ps1(AttrB[2]);
	AttrBV[3] = _mm_set_ps1(AttrB[3]);

	AttrCV[0] = _mm_set_ps1(AttrC[0]);
	AttrCV[1] = _mm_set_ps1(AttrC[1]);
	AttrCV[2] = _mm_set_ps1(AttrC[2]);
	AttrCV[3] = _mm_set_ps1(AttrC[3]);


	int Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
	// Orientation < 0: Clockwise Orientation
	// Orientation == 0: Triangle with Area 0
	if(Area <= 0){
		return;
	}

	fxd_24_8 MinX = fxd_Floor(fxd_Min3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MinY = fxd_Floor(fxd_Min3(AY, BY, CY)) + FXD_HALF;
	fxd_24_8 MaxX = fxd_Floor(fxd_Max3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MaxY = fxd_Floor(fxd_Max3(AY, BY, CY)) + FXD_HALF;

	if(MinX < FXD_HALF){
		MinX = FXD_HALF;
	}
	if(MinY < FXD_HALF){
		MinY = FXD_HALF;
	}
	if(MaxX >= IntToFxd(Target->Width) - FXD_HALF){
		MaxX = IntToFxd(Target->Width) - FXD_HALF;
	}
	if(MaxY >= IntToFxd(Target->Height) - FXD_HALF){
		MaxY = IntToFxd(Target->Height) - FXD_HALF;
	}
	//Setup Position Interpolation
	fxd_24_8 Inc0 = (AY - BY);
	fxd_24_8 Inc1 = (BY - CY);
	fxd_24_8 Inc2 = (CY - AY);

	fxd_24_8 RowInc0 = (BX - AX);
	fxd_24_8 RowInc1 = (CX - BX);
	fxd_24_8 RowInc2 = (AX - CX);

	__m128i Inc0V = _mm_set1_epi32(4 * Inc0);
	__m128i Inc1V = _mm_set1_epi32(4 * Inc1);
	__m128i Inc2V = _mm_set1_epi32(4 * Inc2);

	__m128i RowInc0V = _mm_set1_epi32(RowInc0);
	__m128i RowInc1V = _mm_set1_epi32(RowInc1);
	__m128i RowInc2V = _mm_set1_epi32(RowInc2);


	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	__m128i Bias0 = _mm_set1_epi32(fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias1 = _mm_set1_epi32(fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias2 = _mm_set1_epi32(fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN);

	__m128i W0RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, BX, BY, PX, PY));
	__m128i W1RowV = _mm_set1_epi32(fxd_TriOrientationS(BX, BY, CX, CY, PX, PY));
	__m128i W2RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, PX, PY, CX, CY));

	__m128i W0RowBias = _mm_set_epi32(3 * Inc0, 2 * Inc0, Inc0, 0);
	__m128i W1RowBias = _mm_set_epi32(3 * Inc1, 2 * Inc1, Inc1, 0);
	__m128i W2RowBias = _mm_set_epi32(3 * Inc2, 2 * Inc2, Inc2, 0);

	W0RowV = _mm_add_epi32(W0RowV, W0RowBias);
	W1RowV = _mm_add_epi32(W1RowV, W1RowBias);
	W2RowV = _mm_add_epi32(W2RowV, W2RowBias);




	//Setup Attribute Interpolation
	float AttrInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float AttrInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float AttrInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float AttrRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float AttrRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float AttrRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	__m128 AttrRowInc0V = _mm_set_ps1(AttrRowInc0);
	__m128 AttrRowInc1V = _mm_set_ps1(AttrRowInc1);
	__m128 AttrRowInc2V = _mm_set_ps1(AttrRowInc2);

	__m128 AttrW0RowV = _mm_div_ps(Fxd4ToFloat(W0RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 AttrW1RowV = _mm_div_ps(Fxd4ToFloat(W1RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 AttrW2RowV = _mm_div_ps(Fxd4ToFloat(W2RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));


	__m128 AttrInc0V = _mm_set_ps1(4.0f * AttrInc0);
	__m128 AttrInc1V = _mm_set_ps1(4.0f * AttrInc1);
	__m128 AttrInc2V = _mm_set_ps1(4.0f * AttrInc2);

	__m128 AttrWARowV[4], AttrWBRowV[4], AttrWCRowV[4];
	AttrWARowV[0] = _mm_mul_ps(AttrAV[0], AttrW1RowV);
	AttrWARowV[1] = _mm_mul_ps(AttrAV[1], AttrW1RowV);
	AttrWARowV[2] = _mm_mul_ps(AttrAV[2], AttrW1RowV);
	AttrWARowV[3] = _mm_mul_ps(AttrAV[3], AttrW1RowV);

	AttrWBRowV[0] = _mm_mul_ps(AttrBV[0], AttrW2RowV);
	AttrWBRowV[1] = _mm_mul_ps(AttrBV[1], AttrW2RowV);
	AttrWBRowV[2] = _mm_mul_ps(AttrBV[2], AttrW2RowV);
	AttrWBRowV[3] = _mm_mul_ps(AttrBV[3], AttrW2RowV);

	AttrWCRowV[0] = _mm_mul_ps(AttrCV[0], AttrW0RowV);
	AttrWCRowV[1] = _mm_mul_ps(AttrCV[1], AttrW0RowV);
	AttrWCRowV[2] = _mm_mul_ps(AttrCV[2], AttrW0RowV);
	AttrWCRowV[3] = _mm_mul_ps(AttrCV[3], AttrW0RowV);


	__m128 AttrAIncV[4], AttrBIncV[4], AttrCIncV[4];
	AttrAIncV[0] = _mm_mul_ps(AttrAV[0], AttrInc1V);
	AttrAIncV[1] = _mm_mul_ps(AttrAV[1], AttrInc1V);
	AttrAIncV[2] = _mm_mul_ps(AttrAV[2], AttrInc1V);
	AttrAIncV[3] = _mm_mul_ps(AttrAV[3], AttrInc1V);

	AttrBIncV[0] = _mm_mul_ps(AttrBV[0], AttrInc2V);
	AttrBIncV[1] = _mm_mul_ps(AttrBV[1], AttrInc2V);
	AttrBIncV[2] = _mm_mul_ps(AttrBV[2], AttrInc2V);
	AttrBIncV[3] = _mm_mul_ps(AttrBV[3], AttrInc2V);

	AttrCIncV[0] = _mm_mul_ps(AttrCV[0], AttrInc0V);
	AttrCIncV[1] = _mm_mul_ps(AttrCV[1], AttrInc0V);
	AttrCIncV[2] = _mm_mul_ps(AttrCV[2], AttrInc0V);
	AttrCIncV[3] = _mm_mul_ps(AttrCV[3], AttrInc0V);

	__m128 AttrARowIncV[4], AttrBRowIncV[4], AttrCRowIncV[4];
	AttrARowIncV[0] = _mm_mul_ps(AttrAV[0], AttrRowInc1V);
	AttrARowIncV[1] = _mm_mul_ps(AttrAV[1], AttrRowInc1V);
	AttrARowIncV[2] = _mm_mul_ps(AttrAV[2], AttrRowInc1V);
	AttrARowIncV[3] = _mm_mul_ps(AttrAV[3], AttrRowInc1V);

	AttrBRowIncV[0] = _mm_mul_ps(AttrBV[0], AttrRowInc2V);
	AttrBRowIncV[1] = _mm_mul_ps(AttrBV[1], AttrRowInc2V);
	AttrBRowIncV[2] = _mm_mul_ps(AttrBV[2], AttrRowInc2V);
	AttrBRowIncV[3] = _mm_mul_ps(AttrBV[3], AttrRowInc2V);

	AttrCRowIncV[0] = _mm_mul_ps(AttrCV[0], AttrRowInc0V);
	AttrCRowIncV[1] = _mm_mul_ps(AttrCV[1], AttrRowInc0V);
	AttrCRowIncV[2] = _mm_mul_ps(AttrCV[2], AttrRowInc0V);
	AttrCRowIncV[3] = _mm_mul_ps(AttrCV[3], AttrRowInc0V);


	//Add Top Left Rule Bias after Attribute Setup for correct attribute interpolation
	W0RowV = _mm_add_epi32(W0RowV, Bias0);
	W1RowV = _mm_add_epi32(W1RowV, Bias1);
	W2RowV = _mm_add_epi32(W2RowV, Bias2);

	unsigned *Row = (Target->Data + FxdToIntF(PY) * Target->Width + FxdToIntF(PX));

	fxd_24_8 ModuloMask = ~(4 * FXD_ONE - 1);

	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		__m128i W0V = W0RowV;
		__m128i W1V = W1RowV;
		__m128i W2V = W2RowV;

		__m128 AttrWAV[4];
		__m128 AttrWBV[4];
		__m128 AttrWCV[4];

		memcpy(AttrWAV, AttrWARowV, 4 * sizeof(*AttrWAV));
		memcpy(AttrWBV, AttrWBRowV, 4 * sizeof(*AttrWBV));
		memcpy(AttrWCV, AttrWCRowV, 4 * sizeof(*AttrWCV));


		__m128i *Pixels = (__m128i *)Row;
		fxd_24_8 X = MinX;
		for(; X < (((MaxX - MinX) & ModuloMask) + MinX); X += 4 * FXD_ONE){
			__m128 fColorV[4];
			fColorV[0] = _mm_add_ps(AttrWAV[0], AttrWBV[0]);
			fColorV[0] = _mm_add_ps(fColorV[0], AttrWCV[0]);

			fColorV[1] = _mm_add_ps(AttrWAV[1], AttrWBV[1]);
			fColorV[1] = _mm_add_ps(fColorV[1], AttrWCV[1]);

			fColorV[2] = _mm_add_ps(AttrWAV[2], AttrWBV[2]);
			fColorV[2] = _mm_add_ps(fColorV[2], AttrWCV[2]);

			fColorV[3] = _mm_add_ps(AttrWAV[3], AttrWBV[3]);
			fColorV[3] = _mm_add_ps(fColorV[3], AttrWCV[3]);

			__m128i AttrColorV = Float4ToARGBSSE(fColorV);


			__m128i Mask = _mm_or_si128(W0V, W1V);
			Mask = _mm_or_si128(W2V, Mask);
			__m128i PixelV = _mm_lddqu_si128(Pixels);
			__m128i MaskLt = _mm_cmplt_epi32(Mask, _mm_setzero_si128());
			__m128i Tmp = _mm_blendv_epi8(AttrColorV, PixelV, MaskLt);
			_mm_storeu_si128(Pixels, Tmp);
			Pixels++;

			W0V = _mm_add_epi32(Inc0V, W0V);
			W1V = _mm_add_epi32(Inc1V, W1V);
			W2V = _mm_add_epi32(Inc2V, W2V);

			AttrWAV[0] = _mm_add_ps(AttrWAV[0], AttrAIncV[0]);
			AttrWAV[1] = _mm_add_ps(AttrWAV[1], AttrAIncV[1]);
			AttrWAV[2] = _mm_add_ps(AttrWAV[2], AttrAIncV[2]);
			AttrWAV[3] = _mm_add_ps(AttrWAV[3], AttrAIncV[3]);

			AttrWBV[0] = _mm_add_ps(AttrWBV[0], AttrBIncV[0]);
			AttrWBV[1] = _mm_add_ps(AttrWBV[1], AttrBIncV[1]);
			AttrWBV[2] = _mm_add_ps(AttrWBV[2], AttrBIncV[2]);
			AttrWBV[3] = _mm_add_ps(AttrWBV[3], AttrBIncV[3]);

			AttrWCV[0] = _mm_add_ps(AttrWCV[0], AttrCIncV[0]);
			AttrWCV[1] = _mm_add_ps(AttrWCV[1], AttrCIncV[1]);
			AttrWCV[2] = _mm_add_ps(AttrWCV[2], AttrCIncV[2]);
			AttrWCV[3] = _mm_add_ps(AttrWCV[3], AttrCIncV[3]);
		}

		unsigned *Pixel = (unsigned *)Pixels;
		fxd_24_8 W0 = _mm_cvtsi128_si32(W0V);
		fxd_24_8 W1 = _mm_cvtsi128_si32(W1V);
		fxd_24_8 W2 = _mm_cvtsi128_si32(W2V);

		float AttrWA[4], AttrWB[4], AttrWC[4];
		AttrWA[0] = _mm_cvtss_f32(AttrWAV[0]);
		AttrWA[1] = _mm_cvtss_f32(AttrWAV[1]);
		AttrWA[2] = _mm_cvtss_f32(AttrWAV[2]);
		AttrWA[3] = _mm_cvtss_f32(AttrWAV[3]);

		AttrWB[0] = _mm_cvtss_f32(AttrWBV[0]);
		AttrWB[1] = _mm_cvtss_f32(AttrWBV[1]);
		AttrWB[2] = _mm_cvtss_f32(AttrWBV[2]);
		AttrWB[3] = _mm_cvtss_f32(AttrWBV[3]);

		AttrWC[0] = _mm_cvtss_f32(AttrWCV[0]);
		AttrWC[1] = _mm_cvtss_f32(AttrWCV[1]);
		AttrWC[2] = _mm_cvtss_f32(AttrWCV[2]);
		AttrWC[3] = _mm_cvtss_f32(AttrWCV[3]);

		float AttrAInc[4], AttrBInc[4], AttrCInc[4];
		AttrAInc[0] = _mm_cvtss_f32(AttrAIncV[0]) / 4.0f;
		AttrAInc[1] = _mm_cvtss_f32(AttrAIncV[1]) / 4.0f;
		AttrAInc[2] = _mm_cvtss_f32(AttrAIncV[2]) / 4.0f;
		AttrAInc[3] = _mm_cvtss_f32(AttrAIncV[3]) / 4.0f;

		AttrBInc[0] = _mm_cvtss_f32(AttrBIncV[0]) / 4.0f;
		AttrBInc[1] = _mm_cvtss_f32(AttrBIncV[1]) / 4.0f;
		AttrBInc[2] = _mm_cvtss_f32(AttrBIncV[2]) / 4.0f;
		AttrBInc[3] = _mm_cvtss_f32(AttrBIncV[3]) / 4.0f;

		AttrCInc[0] = _mm_cvtss_f32(AttrCIncV[0]) / 4.0f;
		AttrCInc[1] = _mm_cvtss_f32(AttrCIncV[1]) / 4.0f;
		AttrCInc[2] = _mm_cvtss_f32(AttrCIncV[2]) / 4.0f;
		AttrCInc[3] = _mm_cvtss_f32(AttrCIncV[3]) / 4.0f;


		while(X <= MaxX){
			unsigned tmp = *Pixel;

			float fColor[4] = {0};
			fColor[0] = AttrWA[0] + AttrWB[0] + AttrWC[0];
			fColor[1] = AttrWA[1] + AttrWB[1] + AttrWC[1];
			fColor[2] = AttrWA[2] + AttrWB[2] + AttrWC[2];
			fColor[3] = AttrWA[3] + AttrWB[3] + AttrWC[3];


			unsigned AttrColor = Float4ToARGB(fColor);

			tmp = ((W0 | W1 | W2) >= 0) ? AttrColor : tmp;
			*Pixel++ = tmp;
			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;

			AttrWA[0] += AttrAInc[0];
			AttrWA[1] += AttrAInc[1];
			AttrWA[2] += AttrAInc[2];
			AttrWA[3] += AttrAInc[3];

			AttrWB[0] += AttrBInc[0];
			AttrWB[1] += AttrBInc[1];
			AttrWB[2] += AttrBInc[2];
			AttrWB[3] += AttrBInc[3];

			AttrWC[0] += AttrCInc[0];
			AttrWC[1] += AttrCInc[1];
			AttrWC[2] += AttrCInc[2];
			AttrWC[3] += AttrCInc[3];

			X += FXD_ONE;
		}

		Row += Target->Width;
		W0RowV = _mm_add_epi32(RowInc0V, W0RowV);
		W1RowV = _mm_add_epi32(RowInc1V, W1RowV);
		W2RowV = _mm_add_epi32(RowInc2V, W2RowV);

		AttrWARowV[0] = _mm_add_ps(AttrWARowV[0], AttrARowIncV[0]);
		AttrWARowV[1] = _mm_add_ps(AttrWARowV[1], AttrARowIncV[1]);
		AttrWARowV[2] = _mm_add_ps(AttrWARowV[2], AttrARowIncV[2]);
		AttrWARowV[3] = _mm_add_ps(AttrWARowV[3], AttrARowIncV[3]);

		AttrWBRowV[0] = _mm_add_ps(AttrWBRowV[0], AttrBRowIncV[0]);
		AttrWBRowV[1] = _mm_add_ps(AttrWBRowV[1], AttrBRowIncV[1]);
		AttrWBRowV[2] = _mm_add_ps(AttrWBRowV[2], AttrBRowIncV[2]);
		AttrWBRowV[3] = _mm_add_ps(AttrWBRowV[3], AttrBRowIncV[3]);

		AttrWCRowV[0] = _mm_add_ps(AttrWCRowV[0], AttrCRowIncV[0]);
		AttrWCRowV[1] = _mm_add_ps(AttrWCRowV[1], AttrCRowIncV[1]);
		AttrWCRowV[2] = _mm_add_ps(AttrWCRowV[2], AttrCRowIncV[2]);
		AttrWCRowV[3] = _mm_add_ps(AttrWCRowV[3], AttrCRowIncV[3]);
	}
}



internal void fxd_RasterizeTriSSE2(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	struct DepthBuffer *DepthBuffer
){
	//Based on https://fgiesen.wordpress.com/2013/02/08/triangle-rasterization-in-practice/
	//Input is Y-Down Counter-Clockwise tri. But the math is for Y-Up coordinate systems
	//Change the orientation by swapping the order of the second and third vertex
	//Then process this as a Y-Up Counter-Clockwise try
	float AW = FxdToFloat(_AW); fxd_24_8 AX = _AX; fxd_24_8 AY = _AY; float AZ = FxdToFloat(_AZ) / AW;
	float BW = FxdToFloat(_CW); fxd_24_8 BX = _CX; fxd_24_8 BY = _CY; float BZ = FxdToFloat(_CZ) / BW;
	float CW = FxdToFloat(_BW); fxd_24_8 CX = _BX; fxd_24_8 CY = _BY; float CZ = FxdToFloat(_BZ) / CW;

	float *AttrA = _AttrA;
	float *AttrB = _AttrC;
	float *AttrC = _AttrB;

	__m128 AttrAV[4], AttrBV[4], AttrCV[4];
	AttrAV[0] = _mm_set_ps1(AttrA[0]);
	AttrAV[1] = _mm_set_ps1(AttrA[1]);
	AttrAV[2] = _mm_set_ps1(AttrA[2]);
	AttrAV[3] = _mm_set_ps1(AttrA[3]);


	AttrBV[0] = _mm_set_ps1(AttrB[0]);
	AttrBV[1] = _mm_set_ps1(AttrB[1]);
	AttrBV[2] = _mm_set_ps1(AttrB[2]);
	AttrBV[3] = _mm_set_ps1(AttrB[3]);

	AttrCV[0] = _mm_set_ps1(AttrC[0]);
	AttrCV[1] = _mm_set_ps1(AttrC[1]);
	AttrCV[2] = _mm_set_ps1(AttrC[2]);
	AttrCV[3] = _mm_set_ps1(AttrC[3]);

	__m128 AZV = _mm_set_ps1(AZ);
	__m128 BZV = _mm_set_ps1(BZ);
	__m128 CZV = _mm_set_ps1(CZ);

	__m128 AWV = _mm_set_ps1(AW);
	__m128 BWV = _mm_set_ps1(BW);
	__m128 CWV = _mm_set_ps1(CW);

	int Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
	// Orientation < 0: Clockwise Orientation
	// Orientation == 0: Triangle with Area 0
	if(Area <= 0){
		return;
	}

	fxd_24_8 MinX = fxd_Floor(fxd_Min3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MinY = fxd_Floor(fxd_Min3(AY, BY, CY)) + FXD_HALF;
	fxd_24_8 MaxX = fxd_Floor(fxd_Max3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MaxY = fxd_Floor(fxd_Max3(AY, BY, CY)) + FXD_HALF;

	if(MinX < FXD_HALF){
		MinX = FXD_HALF;
	}
	if(MinY < FXD_HALF){
		MinY = FXD_HALF;
	}
	if(MaxX >= IntToFxd(Target->Width) - FXD_HALF){
		MaxX = IntToFxd(Target->Width) - FXD_HALF;
	}
	if(MaxY >= IntToFxd(Target->Height) - FXD_HALF){
		MaxY = IntToFxd(Target->Height) - FXD_HALF;
	}
	//Setup Position Interpolation
	fxd_24_8 Inc0 = (AY - BY);
	fxd_24_8 Inc1 = (BY - CY);
	fxd_24_8 Inc2 = (CY - AY);

	fxd_24_8 RowInc0 = (BX - AX);
	fxd_24_8 RowInc1 = (CX - BX);
	fxd_24_8 RowInc2 = (AX - CX);

	__m128i Inc0V = _mm_set1_epi32(4 * Inc0);
	__m128i Inc1V = _mm_set1_epi32(4 * Inc1);
	__m128i Inc2V = _mm_set1_epi32(4 * Inc2);

	__m128i RowInc0V = _mm_set1_epi32(RowInc0);
	__m128i RowInc1V = _mm_set1_epi32(RowInc1);
	__m128i RowInc2V = _mm_set1_epi32(RowInc2);


	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	__m128i Bias0 = _mm_set1_epi32(fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias1 = _mm_set1_epi32(fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias2 = _mm_set1_epi32(fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN);

	__m128i W0RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, BX, BY, PX, PY));
	__m128i W1RowV = _mm_set1_epi32(fxd_TriOrientationS(BX, BY, CX, CY, PX, PY));
	__m128i W2RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, PX, PY, CX, CY));

	__m128i W0RowBias = _mm_set_epi32(3 * Inc0, 2 * Inc0, Inc0, 0);
	__m128i W1RowBias = _mm_set_epi32(3 * Inc1, 2 * Inc1, Inc1, 0);
	__m128i W2RowBias = _mm_set_epi32(3 * Inc2, 2 * Inc2, Inc2, 0);

	W0RowV = _mm_add_epi32(W0RowV, W0RowBias);
	W1RowV = _mm_add_epi32(W1RowV, W1RowBias);
	W2RowV = _mm_add_epi32(W2RowV, W2RowBias);




	//Setup Barycentric Interpolation
	float BaryInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float BaryInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float BaryInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float BaryRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float BaryRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float BaryRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	__m128 BaryRowInc0V = _mm_set_ps1(BaryRowInc0);
	__m128 BaryRowInc1V = _mm_set_ps1(BaryRowInc1);
	__m128 BaryRowInc2V = _mm_set_ps1(BaryRowInc2);

	__m128 BaryW0RowV = _mm_div_ps(Fxd4ToFloat(W0RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 BaryW1RowV = _mm_div_ps(Fxd4ToFloat(W1RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 BaryW2RowV = _mm_div_ps(Fxd4ToFloat(W2RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));

	__m128 BaryInc0V = _mm_set_ps1(4.0f * BaryInc0);
	__m128 BaryInc1V = _mm_set_ps1(4.0f * BaryInc1);
	__m128 BaryInc2V = _mm_set_ps1(4.0f * BaryInc2);
	


	__m128 BaryARowV, BaryBRowV, BaryCRowV;
	BaryARowV = BaryW1RowV;
	BaryBRowV = BaryW2RowV;
	BaryCRowV = BaryW0RowV;
	
	__m128 BaryAIncV, BaryBIncV, BaryCIncV;
	BaryAIncV = BaryInc1V;
	BaryBIncV = BaryInc2V;
	BaryCIncV = BaryInc0V;

	__m128 BaryARowIncV, BaryBRowIncV, BaryCRowIncV;
	BaryARowIncV = BaryRowInc1V;
	BaryBRowIncV = BaryRowInc2V;
	BaryCRowIncV = BaryRowInc0V;

	


	//Add Top Left Rule Bias after Attribute Setup for correct attribute interpolation
	W0RowV = _mm_add_epi32(W0RowV, Bias0);
	W1RowV = _mm_add_epi32(W1RowV, Bias1);
	W2RowV = _mm_add_epi32(W2RowV, Bias2);

	unsigned *Row = (Target->Data + FxdToIntF(PY) * Target->Width + FxdToIntF(PX));
	float *DepthRow = (DepthBuffer->Data + FxdToIntF(PY) * DepthBuffer->Width + FxdToIntF(PX));

	fxd_24_8 ModuloMask = ~(4 * FXD_ONE - 1);
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		__m128i W0V = W0RowV;
		__m128i W1V = W1RowV;
		__m128i W2V = W2RowV;

		__m128 BaryAV;
		__m128 BaryBV;
		__m128 BaryCV;

		BaryAV = BaryARowV;
		BaryBV = BaryBRowV;
		BaryCV = BaryCRowV;


		__m128i *Pixels = (__m128i *)Row;
		float *Depths = DepthRow;
		fxd_24_8 X = MinX;
		for(; X < (((MaxX - MinX) & ModuloMask) + MinX); X += 4 * FXD_ONE){
			
			__m128 zA = _mm_mul_ps(BaryAV, AWV);
			__m128 zB = _mm_mul_ps(BaryBV, BWV);
			__m128 zC = _mm_mul_ps(BaryCV, CWV);

			__m128 z = _mm_rcp_ps(_mm_add_ps(zA, _mm_add_ps(zB, zC)));

			__m128 NewDepthAV = _mm_mul_ps(_mm_mul_ps(AZV, AWV), _mm_mul_ps(BaryAV, z));
			__m128 NewDepthBV = _mm_mul_ps(_mm_mul_ps(BZV, BWV), _mm_mul_ps(BaryBV, z));
			__m128 NewDepthCV = _mm_mul_ps(_mm_mul_ps(CZV, CWV), _mm_mul_ps(BaryCV, z));
			__m128 NewDepthV = _mm_add_ps(NewDepthAV, _mm_add_ps(NewDepthBV, NewDepthCV));
			
			__m128 ColorRAV = _mm_mul_ps(_mm_mul_ps(AttrAV[0], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorRBV = _mm_mul_ps(_mm_mul_ps(AttrBV[0], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorRCV = _mm_mul_ps(_mm_mul_ps(AttrCV[0], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorRV = _mm_add_ps(ColorRAV, _mm_add_ps(ColorRBV, ColorRCV));

			__m128 ColorGAV = _mm_mul_ps(_mm_mul_ps(AttrAV[1], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorGBV = _mm_mul_ps(_mm_mul_ps(AttrBV[1], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorGCV = _mm_mul_ps(_mm_mul_ps(AttrCV[1], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorGV = _mm_add_ps(ColorGAV, _mm_add_ps(ColorGBV, ColorGCV));

			__m128 ColorBAV = _mm_mul_ps(_mm_mul_ps(AttrAV[2], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorBBV = _mm_mul_ps(_mm_mul_ps(AttrBV[2], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorBCV = _mm_mul_ps(_mm_mul_ps(AttrCV[2], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorBV = _mm_add_ps(ColorBAV, _mm_add_ps(ColorBBV, ColorBCV));

			__m128 ColorAAV = _mm_mul_ps(_mm_mul_ps(AttrAV[3], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorABV = _mm_mul_ps(_mm_mul_ps(AttrBV[3], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorACV = _mm_mul_ps(_mm_mul_ps(AttrCV[3], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorAV = _mm_add_ps(ColorAAV, _mm_add_ps(ColorABV, ColorACV));

			__m128 fColorV[4];
			fColorV[0] = ColorRV;
			fColorV[1] = ColorGV;
			fColorV[2] = ColorBV;
			fColorV[3] = ColorAV;

			__m128i AttrColorV = Float4ToARGBSSE(fColorV);


			__m128 DepthV = _mm_loadu_ps(Depths);
			__m128 DepthMaskGt = _mm_cmpgt_ps(NewDepthV, DepthV);
			DepthMaskGt = _mm_xor_ps(DepthMaskGt, _mm_castsi128_ps(_mm_set1_epi32(0xffffffff)));

		

			__m128i PixelCoverageMask = _mm_or_si128(W0V, W1V);
			PixelCoverageMask = _mm_or_si128(W2V, PixelCoverageMask);
			__m128i PixelCoverageMaskLt = _mm_cmplt_epi32(PixelCoverageMask, _mm_setzero_si128());
			__m128i Mask = _mm_andnot_si128(PixelCoverageMaskLt, _mm_castps_si128(DepthMaskGt));


			

			__m128i PixelV = _mm_lddqu_si128(Pixels);
			__m128i TmpColor = _mm_blendv_epi8(PixelV, AttrColorV, Mask);
			__m128 TmpDepth = _mm_blendv_ps(DepthV, NewDepthV, _mm_castsi128_ps(Mask));
			_mm_storeu_si128(Pixels, TmpColor);
			_mm_storeu_ps(Depths, TmpDepth);
			

			W0V = _mm_add_epi32(Inc0V, W0V);
			W1V = _mm_add_epi32(Inc1V, W1V);
			W2V = _mm_add_epi32(Inc2V, W2V);

			BaryAV = _mm_add_ps(BaryAV, BaryAIncV);
			BaryBV = _mm_add_ps(BaryBV, BaryBIncV);
			BaryCV = _mm_add_ps(BaryCV, BaryCIncV);
			

			Pixels++;
			Depths += 4;
		}

		
		fxd_24_8 W0 = _mm_cvtsi128_si32(W0V);
		fxd_24_8 W1 = _mm_cvtsi128_si32(W1V);
		fxd_24_8 W2 = _mm_cvtsi128_si32(W2V);

		float BaryA, BaryB, BaryC;
		BaryA = _mm_cvtss_f32(BaryAV);
		BaryB = _mm_cvtss_f32(BaryBV);
		BaryC = _mm_cvtss_f32(BaryCV);


		float BaryAInc,BaryBInc, BaryCInc;
		BaryAInc = _mm_cvtss_f32(BaryAIncV) / 4.0f;
		BaryBInc = _mm_cvtss_f32(BaryBIncV) / 4.0f;
		BaryCInc = _mm_cvtss_f32(BaryCIncV) / 4.0f;

		unsigned *Pixel = (unsigned *)Pixels;
		while(X <= MaxX){

			float z = 1.0f / (BaryA * AW + BaryB * BW + BaryC * CW);
			float NewDepth = BaryA * AZ * AW * z + BaryB * BZ * BW * z + BaryC * CZ * CW * z;
			float fColor[4] = {0};
			fColor[0] = (AttrA[0] * AW) * BaryA * z + (AttrB[0] * BW) * BaryB * z + (AttrC[0] * CW) * BaryC * z;
			fColor[1] = (AttrA[1] * AW) * BaryA * z + (AttrB[1] * BW) * BaryB * z + (AttrC[1] * CW) * BaryC * z;
			fColor[2] = (AttrA[2] * AW) * BaryA * z + (AttrB[2] * BW) * BaryB * z + (AttrC[2] * CW) * BaryC * z;
			fColor[3] = (AttrA[3] * AW) * BaryA * z + (AttrB[3] * BW) * BaryB * z + (AttrC[3] * CW) * BaryC * z;
			unsigned AttrColor = Float4ToARGB(fColor);
			
			
			unsigned TmpPixel = *Pixel;
			float Depth = *Depths;
			TmpPixel = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? AttrColor : TmpPixel;
			Depth = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? NewDepth : Depth;
			*Pixel = TmpPixel;
			*Depths = Depth;

			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;
			BaryA += BaryAInc;
			BaryB += BaryBInc;
			BaryC += BaryCInc;

			X += FXD_ONE;
			Depths++;
			Pixel++;
		}

		Row += Target->Width;
		DepthRow += DepthBuffer->Width;
		W0RowV = _mm_add_epi32(RowInc0V, W0RowV);
		W1RowV = _mm_add_epi32(RowInc1V, W1RowV);
		W2RowV = _mm_add_epi32(RowInc2V, W2RowV);

		BaryARowV = _mm_add_ps(BaryARowV, BaryARowIncV);
		BaryBRowV = _mm_add_ps(BaryBRowV, BaryBRowIncV);
		BaryCRowV = _mm_add_ps(BaryCRowV, BaryCRowIncV);
	}
}

internal void fxd_RasterizeTriSSE3(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	struct DepthBuffer *DepthBuffer
){
	//Based on https://fgiesen.wordpress.com/2013/02/08/triangle-rasterization-in-practice/
	//Input is Y-Down Counter-Clockwise tri. But the math is for Y-Up coordinate systems
	//Change the orientation by swapping the order of the second and third vertex
	//Then process this as a Y-Up Counter-Clockwise try
	float AW = FxdToFloat(_AW); fxd_24_8 AX = _AX; fxd_24_8 AY = _AY; float AZ = FxdToFloat(_AZ) / AW;
	float BW = FxdToFloat(_CW); fxd_24_8 BX = _CX; fxd_24_8 BY = _CY; float BZ = FxdToFloat(_CZ) / BW;
	float CW = FxdToFloat(_BW); fxd_24_8 CX = _BX; fxd_24_8 CY = _BY; float CZ = FxdToFloat(_BZ) / CW;

	float *AttrA = _AttrA;
	float *AttrB = _AttrC;
	float *AttrC = _AttrB;

	__m128 AttrAV[4], AttrBV[4], AttrCV[4];
	AttrAV[0] = _mm_set_ps1(AttrA[0]);
	AttrAV[1] = _mm_set_ps1(AttrA[1]);
	AttrAV[2] = _mm_set_ps1(AttrA[2]);
	AttrAV[3] = _mm_set_ps1(AttrA[3]);


	AttrBV[0] = _mm_set_ps1(AttrB[0]);
	AttrBV[1] = _mm_set_ps1(AttrB[1]);
	AttrBV[2] = _mm_set_ps1(AttrB[2]);
	AttrBV[3] = _mm_set_ps1(AttrB[3]);

	AttrCV[0] = _mm_set_ps1(AttrC[0]);
	AttrCV[1] = _mm_set_ps1(AttrC[1]);
	AttrCV[2] = _mm_set_ps1(AttrC[2]);
	AttrCV[3] = _mm_set_ps1(AttrC[3]);

	__m128 AZV = _mm_set_ps1(AZ);
	__m128 BZV = _mm_set_ps1(BZ);
	__m128 CZV = _mm_set_ps1(CZ);

	__m128 AWV = _mm_set_ps1(AW);
	__m128 BWV = _mm_set_ps1(BW);
	__m128 CWV = _mm_set_ps1(CW);

	int Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
	// Orientation < 0: Clockwise Orientation
	// Orientation == 0: Triangle with Area 0
	if(Area <= 0){
		return;
	}

	fxd_24_8 MinX = fxd_Floor(fxd_Min3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MinY = fxd_Floor(fxd_Min3(AY, BY, CY)) + FXD_HALF;
	fxd_24_8 MaxX = fxd_Floor(fxd_Max3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MaxY = fxd_Floor(fxd_Max3(AY, BY, CY)) + FXD_HALF;

	if(MinX < FXD_HALF){
		MinX = FXD_HALF;
	}
	if(MinY < FXD_HALF){
		MinY = FXD_HALF;
	}
	if(MaxX >= IntToFxd(Target->Width) - FXD_HALF){
		MaxX = IntToFxd(Target->Width) - FXD_HALF;
	}
	if(MaxY >= IntToFxd(Target->Height) - FXD_HALF){
		MaxY = IntToFxd(Target->Height) - FXD_HALF;
	}
	//Setup Position Interpolation
	fxd_24_8 Inc0 = (AY - BY);
	fxd_24_8 Inc1 = (BY - CY);
	fxd_24_8 Inc2 = (CY - AY);

	fxd_24_8 RowInc0 = (BX - AX);
	fxd_24_8 RowInc1 = (CX - BX);
	fxd_24_8 RowInc2 = (AX - CX);

	__m128i Inc0V = _mm_set1_epi32(4 * Inc0);
	__m128i Inc1V = _mm_set1_epi32(4 * Inc1);
	__m128i Inc2V = _mm_set1_epi32(4 * Inc2);

	__m128i RowInc0V = _mm_set1_epi32(RowInc0);
	__m128i RowInc1V = _mm_set1_epi32(RowInc1);
	__m128i RowInc2V = _mm_set1_epi32(RowInc2);


	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	__m128i Bias0 = _mm_set1_epi32(fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias1 = _mm_set1_epi32(fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN);
	__m128i Bias2 = _mm_set1_epi32(fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN);

	__m128i W0RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, BX, BY, PX, PY));
	__m128i W1RowV = _mm_set1_epi32(fxd_TriOrientationS(BX, BY, CX, CY, PX, PY));
	__m128i W2RowV = _mm_set1_epi32(fxd_TriOrientationS(AX, AY, PX, PY, CX, CY));

	__m128i W0RowBias = _mm_set_epi32(3 * Inc0, 2 * Inc0, Inc0, 0);
	__m128i W1RowBias = _mm_set_epi32(3 * Inc1, 2 * Inc1, Inc1, 0);
	__m128i W2RowBias = _mm_set_epi32(3 * Inc2, 2 * Inc2, Inc2, 0);

	W0RowV = _mm_add_epi32(W0RowV, W0RowBias);
	W1RowV = _mm_add_epi32(W1RowV, W1RowBias);
	W2RowV = _mm_add_epi32(W2RowV, W2RowBias);




	//Setup Barycentric Interpolation
	float BaryInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float BaryInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float BaryInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float BaryRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float BaryRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float BaryRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	__m128 BaryRowInc0V = _mm_set_ps1(BaryRowInc0);
	__m128 BaryRowInc1V = _mm_set_ps1(BaryRowInc1);
	__m128 BaryRowInc2V = _mm_set_ps1(BaryRowInc2);

	__m128 BaryW0RowV = _mm_div_ps(Fxd4ToFloat(W0RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 BaryW1RowV = _mm_div_ps(Fxd4ToFloat(W1RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));
	__m128 BaryW2RowV = _mm_div_ps(Fxd4ToFloat(W2RowV), Fxd4ToFloat(_mm_set1_epi32(Area)));

	__m128 BaryInc0V = _mm_set_ps1(4.0f * BaryInc0);
	__m128 BaryInc1V = _mm_set_ps1(4.0f * BaryInc1);
	__m128 BaryInc2V = _mm_set_ps1(4.0f * BaryInc2);
	


	__m128 BaryARowV, BaryBRowV, BaryCRowV;
	BaryARowV = BaryW1RowV;
	BaryBRowV = BaryW2RowV;
	BaryCRowV = BaryW0RowV;
	
	__m128 BaryAIncV, BaryBIncV, BaryCIncV;
	BaryAIncV = BaryInc1V;
	BaryBIncV = BaryInc2V;
	BaryCIncV = BaryInc0V;

	__m128 BaryARowIncV, BaryBRowIncV, BaryCRowIncV;
	BaryARowIncV = BaryRowInc1V;
	BaryBRowIncV = BaryRowInc2V;
	BaryCRowIncV = BaryRowInc0V;

	


	//Add Top Left Rule Bias after Attribute Setup for correct attribute interpolation
	W0RowV = _mm_add_epi32(W0RowV, Bias0);
	W1RowV = _mm_add_epi32(W1RowV, Bias1);
	W2RowV = _mm_add_epi32(W2RowV, Bias2);

	unsigned *Row = (Target->Data + FxdToIntF(PY) * Target->Width + FxdToIntF(PX));
	float *DepthRow = (DepthBuffer->Data + FxdToIntF(PY) * DepthBuffer->Width + FxdToIntF(PX));

	fxd_24_8 ModuloMask = ~(4 * FXD_ONE - 1);
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		__m128i W0V = W0RowV;
		__m128i W1V = W1RowV;
		__m128i W2V = W2RowV;

		__m128 BaryAV;
		__m128 BaryBV;
		__m128 BaryCV;

		BaryAV = BaryARowV;
		BaryBV = BaryBRowV;
		BaryCV = BaryCRowV;


		__m128i *Pixels = (__m128i *)Row;
		float *Depths = DepthRow;
		fxd_24_8 X = MinX;
		for(; X < (((MaxX - MinX) & ModuloMask) + MinX); X += 4 * FXD_ONE){
			
			__m128 zA = _mm_mul_ps(BaryAV, AWV);
			__m128 zB = _mm_mul_ps(BaryBV, BWV);
			__m128 zC = _mm_mul_ps(BaryCV, CWV);

			__m128 z = _mm_rcp_ps(_mm_add_ps(zA, _mm_add_ps(zB, zC)));
			

			__m128 NewDepthAV = _mm_mul_ps(_mm_mul_ps(AZV, AWV), _mm_mul_ps(BaryAV, z));
			__m128 NewDepthBV = _mm_mul_ps(_mm_mul_ps(BZV, BWV), _mm_mul_ps(BaryBV, z));
			__m128 NewDepthCV = _mm_mul_ps(_mm_mul_ps(CZV, CWV), _mm_mul_ps(BaryCV, z));
			__m128 NewDepthV = _mm_add_ps(NewDepthAV, _mm_add_ps(NewDepthBV, NewDepthCV));
			
			__m128 ColorRAV = _mm_mul_ps(_mm_mul_ps(AttrAV[0], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorRBV = _mm_mul_ps(_mm_mul_ps(AttrBV[0], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorRCV = _mm_mul_ps(_mm_mul_ps(AttrCV[0], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorRV = _mm_add_ps(ColorRAV, _mm_add_ps(ColorRBV, ColorRCV));

			__m128 ColorGAV = _mm_mul_ps(_mm_mul_ps(AttrAV[1], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorGBV = _mm_mul_ps(_mm_mul_ps(AttrBV[1], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorGCV = _mm_mul_ps(_mm_mul_ps(AttrCV[1], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorGV = _mm_add_ps(ColorGAV, _mm_add_ps(ColorGBV, ColorGCV));

			__m128 ColorBAV = _mm_mul_ps(_mm_mul_ps(AttrAV[2], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorBBV = _mm_mul_ps(_mm_mul_ps(AttrBV[2], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorBCV = _mm_mul_ps(_mm_mul_ps(AttrCV[2], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorBV = _mm_add_ps(ColorBAV, _mm_add_ps(ColorBBV, ColorBCV));

			__m128 ColorAAV = _mm_mul_ps(_mm_mul_ps(AttrAV[3], AWV), _mm_mul_ps(BaryAV, z));
			__m128 ColorABV = _mm_mul_ps(_mm_mul_ps(AttrBV[3], BWV), _mm_mul_ps(BaryBV, z));
			__m128 ColorACV = _mm_mul_ps(_mm_mul_ps(AttrCV[3], CWV), _mm_mul_ps(BaryCV, z));
			__m128 ColorAV = _mm_add_ps(ColorAAV, _mm_add_ps(ColorABV, ColorACV));

			__m128i PixelV = _mm_lddqu_si128(Pixels);
			__m128 fColorV[4];
			fColorV[0] = ColorRV;
			fColorV[1] = ColorGV;
			fColorV[2] = ColorBV;
			fColorV[3] = ColorAV;

			__m128i AttrColorV = Float4ToARGBSSE(fColorV);

			
			AttrColorV = _mm_shuffle_epi8(AttrColorV, _mm_set_epi8(15, 14, 11, 10, 7, 6, 3, 2, 13, 12, 9, 8, 5, 4, 1, 0));
			__m128i NewColorAR = _mm_unpackhi_epi8(AttrColorV, _mm_setzero_si128());
			__m128i NewColorGB = _mm_unpacklo_epi8(AttrColorV, _mm_setzero_si128());

			__m128i AlphaMask = _mm_shuffle_epi8(NewColorAR, _mm_set_epi8(15, 14, 15, 14, 11, 10, 11, 10, 7, 6, 7, 6, 3, 2, 3, 2));
			__m128i InvAlphaMask = _mm_sub_epi16(_mm_set1_epi16(255), AlphaMask);

			__m128i OldPixels = _mm_shuffle_epi8(PixelV, _mm_set_epi8(15, 14, 11, 10, 7, 6, 3, 2, 13, 12, 9, 8, 5, 4, 1, 0));
			__m128i OldColorAR = _mm_unpackhi_epi8(OldPixels, _mm_setzero_si128()); ;
			__m128i OldColorGB = _mm_unpacklo_epi8(OldPixels, _mm_setzero_si128());;

			NewColorAR = _mm_mullo_epi16(NewColorAR, AlphaMask);
			NewColorGB = _mm_mullo_epi16(NewColorGB, AlphaMask);
			OldColorAR = _mm_mullo_epi16(OldColorAR, InvAlphaMask);
			OldColorGB = _mm_mullo_epi16(OldColorGB, InvAlphaMask);


			//Division by 0xff approximation 
			NewColorAR = _mm_add_epi16(NewColorAR, _mm_set1_epi16(0x80U));
			NewColorGB = _mm_add_epi16(NewColorGB, _mm_set1_epi16(0x80U));
			NewColorAR = _mm_srli_epi16(NewColorAR, 8);
			NewColorGB = _mm_srli_epi16(NewColorGB, 8);

			OldColorAR = _mm_add_epi16(OldColorAR, _mm_set1_epi16(0x80U));
			OldColorGB = _mm_add_epi16(OldColorGB, _mm_set1_epi16(0x80U));
			OldColorAR = _mm_srli_epi16(OldColorAR, 8);
			OldColorGB = _mm_srli_epi16(OldColorGB, 8);
	
		
			 Assert(_mm_testz_si128(NewColorAR,_mm_set1_epi32(0xff00ff00)));
			 Assert(_mm_testz_si128(NewColorGB,_mm_set1_epi32(0xff00ff00)));
			 Assert(_mm_testz_si128(OldColorAR,_mm_set1_epi32(0xff00ff00)));
			 Assert(_mm_testz_si128(OldColorGB,_mm_set1_epi32(0xff00ff00)));

			__m128i BlendAR = _mm_adds_epi16(NewColorAR, OldColorAR);
			__m128i BlendGB = _mm_adds_epi16(NewColorGB, OldColorGB);
			BlendAR = _mm_shuffle_epi8(BlendAR, _mm_set_epi8(14,12,15,13,10,8,11,9,6,4,7,5,2,0,1,3));
			BlendGB = _mm_shuffle_epi8(BlendGB, _mm_set_epi8(15,13,14,12,11,9,10,8,7,5,6,4,3,1,2,0));
			BlendAR = _mm_and_si128(BlendAR, _mm_set1_epi32(0xffff0000));
			BlendGB = _mm_and_si128(BlendGB, _mm_set1_epi32(0x0000ffff));

			__m128i BlendRes = _mm_or_si128(BlendAR, BlendGB);



			__m128 DepthV = _mm_loadu_ps(Depths);
			__m128 DepthMaskGt = _mm_cmpgt_ps(NewDepthV, DepthV);
			DepthMaskGt = _mm_xor_ps(DepthMaskGt, _mm_castsi128_ps(_mm_set1_epi32(0xffffffff)));

		

			__m128i PixelCoverageMask = _mm_or_si128(W0V, W1V);
			PixelCoverageMask = _mm_or_si128(W2V, PixelCoverageMask);
			__m128i PixelCoverageMaskLt = _mm_cmplt_epi32(PixelCoverageMask, _mm_setzero_si128());
			__m128i Mask = _mm_andnot_si128(PixelCoverageMaskLt, _mm_castps_si128(DepthMaskGt));


			__m128i TmpColor = _mm_blendv_epi8(PixelV, BlendRes, Mask);
			__m128 TmpDepth = _mm_blendv_ps(DepthV, NewDepthV, _mm_castsi128_ps(Mask));
			_mm_storeu_si128(Pixels, TmpColor);
			_mm_storeu_ps(Depths, TmpDepth);
			

			W0V = _mm_add_epi32(Inc0V, W0V);
			W1V = _mm_add_epi32(Inc1V, W1V);
			W2V = _mm_add_epi32(Inc2V, W2V);

			BaryAV = _mm_add_ps(BaryAV, BaryAIncV);
			BaryBV = _mm_add_ps(BaryBV, BaryBIncV);
			BaryCV = _mm_add_ps(BaryCV, BaryCIncV);
			

			Pixels++;
			Depths += 4;
		}

		
		fxd_24_8 W0 = _mm_cvtsi128_si32(W0V);
		fxd_24_8 W1 = _mm_cvtsi128_si32(W1V);
		fxd_24_8 W2 = _mm_cvtsi128_si32(W2V);

		float BaryA, BaryB, BaryC;
		BaryA = _mm_cvtss_f32(BaryAV);
		BaryB = _mm_cvtss_f32(BaryBV);
		BaryC = _mm_cvtss_f32(BaryCV);


		float BaryAInc,BaryBInc, BaryCInc;
		BaryAInc = _mm_cvtss_f32(BaryAIncV) / 4.0f;
		BaryBInc = _mm_cvtss_f32(BaryBIncV) / 4.0f;
		BaryCInc = _mm_cvtss_f32(BaryCIncV) / 4.0f;

		unsigned *Pixel = (unsigned *)Pixels;
		while(X <= MaxX){

			float z = 1.0f / (BaryA * AW + BaryB * BW + BaryC * CW);
			float NewDepth = BaryA * AZ * AW * z + BaryB * BZ * BW * z + BaryC * CZ * CW * z;
			float fColor[4] = {0};
			fColor[0] = (AttrA[0] * AW) * BaryA * z + (AttrB[0] * BW) * BaryB * z + (AttrC[0] * CW) * BaryC * z;
			fColor[1] = (AttrA[1] * AW) * BaryA * z + (AttrB[1] * BW) * BaryB * z + (AttrC[1] * CW) * BaryC * z;
			fColor[2] = (AttrA[2] * AW) * BaryA * z + (AttrB[2] * BW) * BaryB * z + (AttrC[2] * CW) * BaryC * z;
			fColor[3] = (AttrA[3] * AW) * BaryA * z + (AttrB[3] * BW) * BaryB * z + (AttrC[3] * CW) * BaryC * z;
			unsigned AttrColor = Float4ToARGB(fColor);
			
			



			unsigned TmpPixel = *Pixel;
			unsigned short OldColors[4];
			OldColors[0] = (unsigned short)((TmpPixel >> 24) & 0xff);
			OldColors[1] = (unsigned short)((TmpPixel >> 16) & 0xff);
			OldColors[2] = (unsigned short)((TmpPixel >>  8) & 0xff);
			OldColors[3] = (unsigned short)((TmpPixel >>  0) & 0xff);



			unsigned short NewColors[4];
			NewColors[0] = (unsigned short)((AttrColor>> 24) & 0xff) ;
			NewColors[1] = (unsigned short)((AttrColor>> 16) & 0xff) ;
			NewColors[2] = (unsigned short)((AttrColor>>  8) & 0xff) ;
			NewColors[3] = (unsigned short)((AttrColor>>  0) & 0xff) ;

			

			OldColors[1] *= (255 - NewColors[0]); NewColors[1] *= NewColors[0];
			OldColors[2] *= (255 - NewColors[0]); NewColors[2] *= NewColors[0];
			OldColors[3] *= (255 - NewColors[0]); NewColors[3] *= NewColors[0];
			OldColors[0] *= (255 - NewColors[0]); NewColors[0] *= NewColors[0];

			NewColors[0] /= 255; 
			NewColors[1] /= 255; 
			NewColors[2] /= 255; 
			NewColors[3] /= 255; 

			OldColors[0] /= 255;
			OldColors[1] /= 255;
			OldColors[2] /= 255;
			OldColors[3] /= 255;

			NewColors[0] += OldColors[0];
			NewColors[1] += OldColors[1];
			NewColors[2] += OldColors[2];
			NewColors[3] += OldColors[3];

			Assert((NewColors[0] & 0xff00) == 0);
			Assert((NewColors[1] & 0xff00) == 0);
			Assert((NewColors[2] & 0xff00) == 0);
			Assert((NewColors[3] & 0xff00) == 0);

			unsigned BlendedColor = 0;
			BlendedColor |= (unsigned char)NewColors[0] << 24;
			BlendedColor |= (unsigned char)NewColors[1] << 16;
			BlendedColor |= (unsigned char)NewColors[2] <<  8;
			BlendedColor |= (unsigned char)NewColors[3] <<  0;

			float Depth = *Depths;
			TmpPixel = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? BlendedColor : TmpPixel;
			Depth = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? NewDepth : Depth;
			*Pixel = TmpPixel;
			*Depths = Depth;

			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;
			BaryA += BaryAInc;
			BaryB += BaryBInc;
			BaryC += BaryCInc;

			X += FXD_ONE;
			Depths++;
			Pixel++;
		}

		Row += Target->Width;
		DepthRow += DepthBuffer->Width;
		W0RowV = _mm_add_epi32(RowInc0V, W0RowV);
		W1RowV = _mm_add_epi32(RowInc1V, W1RowV);
		W2RowV = _mm_add_epi32(RowInc2V, W2RowV);

		BaryARowV = _mm_add_ps(BaryARowV, BaryARowIncV);
		BaryBRowV = _mm_add_ps(BaryBRowV, BaryBRowIncV);
		BaryCRowV = _mm_add_ps(BaryCRowV, BaryCRowIncV);
	}
}
