#pragma once
#include "application.h"
#include "fxd_tri.h"


internal void fxd_RasterizeTriAVX2(IScreenBuffer *Buffer,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	float *DepthBuffer, int DepthWidth, int DepthHeight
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

	__m256 AttrAV[4], AttrBV[4], AttrCV[4];
	AttrAV[0] = _mm256_set1_ps(AttrA[0]);
	AttrAV[1] = _mm256_set1_ps(AttrA[1]);
	AttrAV[2] = _mm256_set1_ps(AttrA[2]);
	AttrAV[3] = _mm256_set1_ps(AttrA[3]);


	AttrBV[0] = _mm256_set1_ps(AttrB[0]);
	AttrBV[1] = _mm256_set1_ps(AttrB[1]);
	AttrBV[2] = _mm256_set1_ps(AttrB[2]);
	AttrBV[3] = _mm256_set1_ps(AttrB[3]);

	AttrCV[0] = _mm256_set1_ps(AttrC[0]);
	AttrCV[1] = _mm256_set1_ps(AttrC[1]);
	AttrCV[2] = _mm256_set1_ps(AttrC[2]);
	AttrCV[3] = _mm256_set1_ps(AttrC[3]);

	__m256 AZV = _mm256_set1_ps(AZ);
	__m256 BZV = _mm256_set1_ps(BZ);
	__m256 CZV = _mm256_set1_ps(CZ);

	__m256 AWV = _mm256_set1_ps(AW);
	__m256 BWV = _mm256_set1_ps(BW);
	__m256 CWV = _mm256_set1_ps(CW);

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
	if(MaxX >= IntToFxd(Buffer->Width) - FXD_HALF){
		MaxX = IntToFxd(Buffer->Width) - FXD_HALF;
	}
	if(MaxY >= IntToFxd(Buffer->Height) - FXD_HALF){
		MaxY = IntToFxd(Buffer->Height) - FXD_HALF;
	}
	//Setup Position Interpolation
	fxd_24_8 Inc0 = (AY - BY);
	fxd_24_8 Inc1 = (BY - CY);
	fxd_24_8 Inc2 = (CY - AY);

	fxd_24_8 RowInc0 = (BX - AX);
	fxd_24_8 RowInc1 = (CX - BX);
	fxd_24_8 RowInc2 = (AX - CX);

	__m256i Inc0V = _mm256_set1_epi32(8 * Inc0);
	__m256i Inc1V = _mm256_set1_epi32(8 * Inc1);
	__m256i Inc2V = _mm256_set1_epi32(8 * Inc2);

	__m256i RowInc0V = _mm256_set1_epi32(RowInc0);
	__m256i RowInc1V = _mm256_set1_epi32(RowInc1);
	__m256i RowInc2V = _mm256_set1_epi32(RowInc2);


	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	__m256i Bias0 = _mm256_set1_epi32(fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN);
	__m256i Bias1 = _mm256_set1_epi32(fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN);
	__m256i Bias2 = _mm256_set1_epi32(fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN);

	__m256i W0RowV = _mm256_set1_epi32(fxd_TriOrientationS(AX, AY, BX, BY, PX, PY));
	__m256i W1RowV = _mm256_set1_epi32(fxd_TriOrientationS(BX, BY, CX, CY, PX, PY));
	__m256i W2RowV = _mm256_set1_epi32(fxd_TriOrientationS(AX, AY, PX, PY, CX, CY));

	__m256i W0RowBias = _mm256_set_epi32(7 * Inc0, 6 * Inc0, 5 * Inc0, 4 * Inc0, 3 * Inc0, 2 * Inc0, 1 * Inc0, 0 * Inc0);
	__m256i W1RowBias = _mm256_set_epi32(7 * Inc1, 6 * Inc1, 5 * Inc1, 4 * Inc1, 3 * Inc1, 2 * Inc1, 1 * Inc1, 0 * Inc1);
	__m256i W2RowBias = _mm256_set_epi32(7 * Inc2, 6 * Inc2, 5 * Inc2, 4 * Inc2, 3 * Inc2, 2 * Inc2, 1 * Inc2, 0 * Inc2);

	W0RowV = _mm256_add_epi32(W0RowV, W0RowBias);
	W1RowV = _mm256_add_epi32(W1RowV, W1RowBias);
	W2RowV = _mm256_add_epi32(W2RowV, W2RowBias);




	//Setup Barycentric Interpolation
	float BaryInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float BaryInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float BaryInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float BaryRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float BaryRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float BaryRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	__m256 BaryRowInc0V = _mm256_set1_ps(BaryRowInc0);
	__m256 BaryRowInc1V = _mm256_set1_ps(BaryRowInc1);
	__m256 BaryRowInc2V = _mm256_set1_ps(BaryRowInc2);

	__m256 BaryW0RowV = _mm256_div_ps(Fxd8ToFloat(W0RowV), Fxd8ToFloat(_mm256_set1_epi32(Area)));
	__m256 BaryW1RowV = _mm256_div_ps(Fxd8ToFloat(W1RowV), Fxd8ToFloat(_mm256_set1_epi32(Area)));
	__m256 BaryW2RowV = _mm256_div_ps(Fxd8ToFloat(W2RowV), Fxd8ToFloat(_mm256_set1_epi32(Area)));

	__m256 BaryInc0V = _mm256_set1_ps(8.0f * BaryInc0);
	__m256 BaryInc1V = _mm256_set1_ps(8.0f * BaryInc1);
	__m256 BaryInc2V = _mm256_set1_ps(8.0f * BaryInc2);



	__m256 BaryARowV, BaryBRowV, BaryCRowV;
	memcpy(&BaryARowV, &BaryW1RowV, sizeof(BaryARowV));
	memcpy(&BaryBRowV, &BaryW2RowV, sizeof(BaryBRowV));
	memcpy(&BaryCRowV, &BaryW0RowV, sizeof(BaryCRowV));

	__m256 BaryAIncV, BaryBIncV, BaryCIncV;
	memcpy(&BaryAIncV, &BaryInc1V, sizeof(BaryAIncV));
	memcpy(&BaryBIncV, &BaryInc2V, sizeof(BaryBIncV));
	memcpy(&BaryCIncV, &BaryInc0V, sizeof(BaryCIncV));

	__m256 BaryARowIncV, BaryBRowIncV, BaryCRowIncV;
	memcpy(&BaryARowIncV, &BaryRowInc1V, sizeof(BaryARowIncV));
	memcpy(&BaryBRowIncV, &BaryRowInc2V, sizeof(BaryBRowIncV));
	memcpy(&BaryCRowIncV, &BaryRowInc0V, sizeof(BaryCRowIncV));




	//Add Top Left Rule Bias after Attribute Setup for correct attribute interpolation
	W0RowV = _mm256_add_epi32(W0RowV, Bias0);
	W1RowV = _mm256_add_epi32(W1RowV, Bias1);
	W2RowV = _mm256_add_epi32(W2RowV, Bias2);

	unsigned *Row = (Buffer->Data + FxdToIntF(PY) * Buffer->Width + FxdToIntF(PX));
	float *DepthRow = (DepthBuffer + FxdToIntF(PY) * DepthWidth + FxdToIntF(PX));

	fxd_24_8 ModuloMask = ~(8 * FXD_ONE - 1);
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		__m256i W0V = W0RowV;
		__m256i W1V = W1RowV;
		__m256i W2V = W2RowV;

		__m256 BaryAV;
		__m256 BaryBV;
		__m256 BaryCV;

		memcpy(&BaryAV, &BaryARowV, sizeof(BaryAV));
		memcpy(&BaryBV, &BaryBRowV, sizeof(BaryBV));
		memcpy(&BaryCV, &BaryCRowV, sizeof(BaryCV));


		__m256i *Pixels = (__m256i *)Row;
		float *Depths = DepthRow;
		fxd_24_8 X = MinX;
		for(; X < (((MaxX - MinX) & ModuloMask) + MinX); X += 8 * FXD_ONE){

			__m256 zA = _mm256_mul_ps(BaryAV, AWV);
			__m256 zB = _mm256_mul_ps(BaryBV, BWV);
			__m256 zC = _mm256_mul_ps(BaryCV, CWV);

			__m256 z = _mm256_div_ps(_mm256_set1_ps(1.0f), _mm256_add_ps(zA, _mm256_add_ps(zB, zC)));

			__m256 NewDepthAV = _mm256_mul_ps(_mm256_mul_ps(AZV, AWV), _mm256_mul_ps(BaryAV, z));
			__m256 NewDepthBV = _mm256_mul_ps(_mm256_mul_ps(BZV, BWV), _mm256_mul_ps(BaryBV, z));
			__m256 NewDepthCV = _mm256_mul_ps(_mm256_mul_ps(CZV, CWV), _mm256_mul_ps(BaryCV, z));
			__m256 NewDepthV = _mm256_add_ps(NewDepthAV, _mm256_add_ps(NewDepthBV, NewDepthCV));

			__m256 ColorRAV = _mm256_mul_ps(_mm256_mul_ps(AttrAV[0], AWV), _mm256_mul_ps(BaryAV, z));
			__m256 ColorRBV = _mm256_mul_ps(_mm256_mul_ps(AttrBV[0], BWV), _mm256_mul_ps(BaryBV, z));
			__m256 ColorRCV = _mm256_mul_ps(_mm256_mul_ps(AttrCV[0], CWV), _mm256_mul_ps(BaryCV, z));
			__m256 ColorRV = _mm256_add_ps(ColorRAV, _mm256_add_ps(ColorRBV, ColorRCV));

			__m256 ColorGAV = _mm256_mul_ps(_mm256_mul_ps(AttrAV[1], AWV), _mm256_mul_ps(BaryAV, z));
			__m256 ColorGBV = _mm256_mul_ps(_mm256_mul_ps(AttrBV[1], BWV), _mm256_mul_ps(BaryBV, z));
			__m256 ColorGCV = _mm256_mul_ps(_mm256_mul_ps(AttrCV[1], CWV), _mm256_mul_ps(BaryCV, z));
			__m256 ColorGV = _mm256_add_ps(ColorGAV, _mm256_add_ps(ColorGBV, ColorGCV));

			__m256 ColorBAV = _mm256_mul_ps(_mm256_mul_ps(AttrAV[2], AWV), _mm256_mul_ps(BaryAV, z));
			__m256 ColorBBV = _mm256_mul_ps(_mm256_mul_ps(AttrBV[2], BWV), _mm256_mul_ps(BaryBV, z));
			__m256 ColorBCV = _mm256_mul_ps(_mm256_mul_ps(AttrCV[2], CWV), _mm256_mul_ps(BaryCV, z));
			__m256 ColorBV = _mm256_add_ps(ColorBAV, _mm256_add_ps(ColorBBV, ColorBCV));

			__m256 ColorAAV = _mm256_mul_ps(_mm256_mul_ps(AttrAV[3], AWV), _mm256_mul_ps(BaryAV, z));
			__m256 ColorABV = _mm256_mul_ps(_mm256_mul_ps(AttrBV[3], BWV), _mm256_mul_ps(BaryBV, z));
			__m256 ColorACV = _mm256_mul_ps(_mm256_mul_ps(AttrCV[3], CWV), _mm256_mul_ps(BaryCV, z));
			__m256 ColorAV = _mm256_add_ps(ColorAAV, _mm256_add_ps(ColorABV, ColorACV));

			__m256 fColorV[4];
			memcpy(&fColorV[0], &ColorRV, sizeof(*fColorV));
			memcpy(&fColorV[1], &ColorGV, sizeof(*fColorV));
			memcpy(&fColorV[2], &ColorBV, sizeof(*fColorV));
			memcpy(&fColorV[3], &ColorAV, sizeof(*fColorV));

			__m256i AttrColorV = Float4ToARGBAVX(fColorV);


			__m256 DepthV = _mm256_loadu_ps(Depths);
			__m256 DepthMaskGt = _mm256_cmp_ps(NewDepthV, DepthV,_CMP_GT_OS);
			DepthMaskGt = _mm256_xor_ps(DepthMaskGt, _mm256_castsi256_ps(_mm256_set1_epi32(0xffffffff)));



			__m256i PixelCoverageMask = _mm256_or_si256(W0V, W1V);
			PixelCoverageMask = _mm256_or_si256(W2V, PixelCoverageMask);
			__m256i PixelCoverageMaskGt = _mm256_cmpgt_epi32(PixelCoverageMask, _mm256_setzero_si256());
			__m256i PixelCoverageMaskGe = _mm256_cmpeq_epi32(PixelCoverageMask, _mm256_setzero_si256());

			__m256i Mask = _mm256_and_si256(_mm256_or_si256(PixelCoverageMaskGt, PixelCoverageMaskGe), _mm256_castps_si256(DepthMaskGt));




			__m256i PixelV = _mm256_lddqu_si256(Pixels);
			__m256i TmpColor = _mm256_blendv_epi8(PixelV, AttrColorV, Mask);
			__m256 TmpDepth = _mm256_blendv_ps(DepthV, NewDepthV, _mm256_castsi256_ps(Mask));
			_mm256_storeu_si256(Pixels, TmpColor);
			_mm256_storeu_ps(Depths, TmpDepth);


			W0V = _mm256_add_epi32(Inc0V, W0V);
			W1V = _mm256_add_epi32(Inc1V, W1V);
			W2V = _mm256_add_epi32(Inc2V, W2V);

			BaryAV = _mm256_add_ps(BaryAV, BaryAIncV);
			BaryBV = _mm256_add_ps(BaryBV, BaryBIncV);
			BaryCV = _mm256_add_ps(BaryCV, BaryCIncV);


			Pixels++;
			Depths += 8;
		}


		fxd_24_8 W0 = _mm256_cvtsi256_si32(W0V);
		fxd_24_8 W1 = _mm256_cvtsi256_si32(W1V);
		fxd_24_8 W2 = _mm256_cvtsi256_si32(W2V);

		float BaryA, BaryB, BaryC;
		BaryA = _mm256_cvtss_f32(BaryAV);
		BaryB = _mm256_cvtss_f32(BaryBV);
		BaryC = _mm256_cvtss_f32(BaryCV);


		float BaryAInc, BaryBInc, BaryCInc;
		BaryAInc = _mm256_cvtss_f32(BaryAIncV) / 8.0f;
		BaryBInc = _mm256_cvtss_f32(BaryBIncV) / 8.0f;
		BaryCInc = _mm256_cvtss_f32(BaryCIncV) / 8.0f;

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

		Row += Buffer->Width;
		DepthRow += DepthWidth;
		W0RowV = _mm256_add_epi32(RowInc0V, W0RowV);
		W1RowV = _mm256_add_epi32(RowInc1V, W1RowV);
		W2RowV = _mm256_add_epi32(RowInc2V, W2RowV);

		BaryARowV = _mm256_add_ps(BaryARowV, BaryARowIncV);
		BaryBRowV = _mm256_add_ps(BaryBRowV, BaryBRowIncV);
		BaryCRowV = _mm256_add_ps(BaryCRowV, BaryCRowIncV);
	}
}
