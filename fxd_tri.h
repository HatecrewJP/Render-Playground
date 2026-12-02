#pragma once
#include <emmintrin.h>
#include <smmintrin.h>
#include <immintrin.h>
#include "Application.h"
#include "fxd.h"
#include "line.h"

//https://godbolt.org/z/verK5x8Gq

internal inline void fxd_SetPixel(struct RenderTarget *Target, fxd_24_8 X, fxd_24_8 Y, unsigned Color){
	//Assumes that the point is valid
	unsigned *Pixel = Target->Data + FxdToIntF(Y) * Target->Width + FxdToIntF(X);
	*Pixel = Color;
}

internal void fxd_RasterizeTriOutline(struct RenderTarget *Target,
	fxd_24_8 AX, fxd_24_8 AY,
	fxd_24_8 BX, fxd_24_8 BY,
	fxd_24_8 CX, fxd_24_8 CY,
	unsigned Color){
	fxd_BresenhamLine(Target, AX, AY, BX, BY, Color);
	fxd_BresenhamLine(Target, BX, BY, CX, CY, Color);
	fxd_BresenhamLine(Target, CX, CY, AX, AY, Color);
}

internal inline fxd_48_16 fxd_TriOrientationD(
	fxd_24_8 AX, fxd_24_8 AY,
	fxd_24_8 BX, fxd_24_8 BY,
	fxd_24_8 CX, fxd_24_8 CY){
	fxd_48_16 tmp1 = FixedMul((BX - AX), (CY - AY));
	fxd_48_16 tmp2 = FixedMul((BY - AY), (CX - AX));
	return tmp1 - tmp2;
}
internal inline fxd_24_8 fxd_TriOrientationS(
	fxd_24_8 AX, fxd_24_8 AY,
	fxd_24_8 BX, fxd_24_8 BY,
	fxd_24_8 CX, fxd_24_8 CY){
	fxd_24_8 tmp1 = FixedMulS((BX - AX), (CY - AY));
	fxd_24_8 tmp2 = FixedMulS((BY - AY), (CX - AX));
	return tmp1 - tmp2;
}

internal bool fxd_TestTopLeftRule(fxd_24_8 AX, fxd_24_8 AY, fxd_24_8 BX, fxd_24_8 BY){
	bool Horizontal = (AY == BY);
	bool DirLeft = (BX - AX) < 0;
	bool TopEdge = Horizontal && DirLeft;
	bool DownEdge = (AY - BY) < 0;
	return TopEdge || DownEdge;
}



internal void fxd_RasterizeTri(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	struct DepthBuffer *DepthBuffer
){
	//Based on https://fgiesen.wordpress.com/2013/02/08/triangle-rasterization-in-practice/
	//Input is Y-Down Counter-Clockwise tri. But the math is for Y-Up coordinate systems
	//Change the orientation by swapping the order of the second and third vertex
	//Then process this as a Y-Up Counter-Clockwise try
	fxd_24_8 AX = _AX; fxd_24_8 AY = _AY; float AZ = FxdToFloat(_AZ); float AW = FxdToFloat(_AW);
	fxd_24_8 BX = _CX; fxd_24_8 BY = _CY; float BZ = FxdToFloat(_CZ); float BW = FxdToFloat(_CW);
	fxd_24_8 CX = _BX; fxd_24_8 CY = _BY; float CZ = FxdToFloat(_BZ); float CW = FxdToFloat(_BW);
	

	float *AttrA = _AttrA;
	float *AttrB = _AttrC;
	float *AttrC = _AttrB;

	fxd_24_8 Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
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

	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	fxd_24_8 Bias0 = fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias1 = fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias2 = fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN;

	fxd_24_8 W0Row = fxd_TriOrientationS(AX, AY, BX, BY, PX, PY);
	fxd_24_8 W1Row = fxd_TriOrientationS(BX, BY, CX, CY, PX, PY);
	fxd_24_8 W2Row = fxd_TriOrientationS(AX, AY, PX, PY, CX, CY);

	

	//Setup Depth Interpolation
	float DepthW0Row = FxdToFloat(W0Row) / FxdToFloat(Area);
	float DepthW1Row = FxdToFloat(W1Row) / FxdToFloat(Area);
	float DepthW2Row = FxdToFloat(W2Row) / FxdToFloat(Area);

	float DepthInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float DepthInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float DepthInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float DepthRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float DepthRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float DepthRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	float DepthARow = DepthW1Row * AZ;
	float DepthBRow = DepthW2Row * BZ;
	float DepthCRow = DepthW0Row * CZ;

	float DepthAInc = DepthInc1 * AZ;
	float DepthBInc = DepthInc2 * BZ;
	float DepthCInc = DepthInc0 * CZ;

	float DepthARowInc = DepthRowInc1 * AZ;
	float DepthBRowInc = DepthRowInc2 * BZ;
	float DepthCRowInc = DepthRowInc0 * CZ;



	//Setup Attribute Interpolation
	float AttrW0Row = FxdToFloat(W0Row) / FxdToFloat(Area);
	float AttrW1Row = FxdToFloat(W1Row) / FxdToFloat(Area);
	float AttrW2Row = FxdToFloat(W2Row) / FxdToFloat(Area);

	float AttrInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float AttrInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float AttrInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);
	
	float AttrRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float AttrRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float AttrRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);



	float AttrWARow[4] = {0}, AttrWBRow[4] = {0}, AttrWCRow[4] = {0};
	AttrWARow[0] = AttrA[0] * AttrW1Row;
	AttrWARow[1] = AttrA[1] * AttrW1Row;
	AttrWARow[2] = AttrA[2] * AttrW1Row;
	AttrWARow[3] = AttrA[3] * AttrW1Row;
	AttrWBRow[0] = AttrB[0] * AttrW2Row;
	AttrWBRow[1] = AttrB[1] * AttrW2Row;
	AttrWBRow[2] = AttrB[2] * AttrW2Row;
	AttrWBRow[3] = AttrB[3] * AttrW2Row;
	AttrWCRow[0] = AttrC[0] * AttrW0Row;
	AttrWCRow[1] = AttrC[1] * AttrW0Row;
	AttrWCRow[2] = AttrC[2] * AttrW0Row;
	AttrWCRow[3] = AttrC[3] * AttrW0Row;

	float AttrAInc[4], AttrBInc[4], AttrCInc[4];
	AttrAInc[0] = (AttrA[0] * AttrInc1);
	AttrAInc[1] = (AttrA[1] * AttrInc1);
	AttrAInc[2] = (AttrA[2] * AttrInc1);
	AttrAInc[3] = (AttrA[3] * AttrInc1);
	AttrBInc[0] = (AttrB[0] * AttrInc2);
	AttrBInc[1] = (AttrB[1] * AttrInc2);
	AttrBInc[2] = (AttrB[2] * AttrInc2);
	AttrBInc[3] = (AttrB[3] * AttrInc2);
	AttrCInc[0] = (AttrC[0] * AttrInc0);
	AttrCInc[1] = (AttrC[1] * AttrInc0);
	AttrCInc[2] = (AttrC[2] * AttrInc0);
	AttrCInc[3] = (AttrC[3] * AttrInc0);

	float AttrARowInc[4], AttrBRowInc[4], AttrCRowInc[4];
	AttrARowInc[0] = AttrA[0] * AttrRowInc1;
	AttrARowInc[1] = AttrA[1] * AttrRowInc1;
	AttrARowInc[2] = AttrA[2] * AttrRowInc1;
	AttrARowInc[3] = AttrA[3] * AttrRowInc1;
	AttrBRowInc[0] = AttrB[0] * AttrRowInc2;
	AttrBRowInc[1] = AttrB[1] * AttrRowInc2;
	AttrBRowInc[2] = AttrB[2] * AttrRowInc2;
	AttrBRowInc[3] = AttrB[3] * AttrRowInc2;
	AttrCRowInc[0] = AttrC[0] * AttrRowInc0;
	AttrCRowInc[1] = AttrC[1] * AttrRowInc0;
	AttrCRowInc[2] = AttrC[2] * AttrRowInc0;
	AttrCRowInc[3] = AttrC[3] * AttrRowInc0;

	//Add Bias after calculating weights for correct Attribute Interpolation
	W0Row += Bias0;
	W1Row += Bias1;
	W2Row += Bias2;

	int OffsetY = FxdToIntF(PY);
	int OffsetX = FxdToIntF(PX);

	unsigned *Row = Target->Data + OffsetY * Target->Width + OffsetX;
	float *DepthRow = DepthBuffer->Data + OffsetY * DepthBuffer->Width + OffsetX;
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		fxd_24_8 W0 = W0Row;
		fxd_24_8 W1 = W1Row;
		fxd_24_8 W2 = W2Row;

		float DepthA = DepthARow;
		float DepthB = DepthBRow;
		float DepthC = DepthCRow;

		float AttrWA[4];
		float AttrWB[4];
		float AttrWC[4];

		memcpy(AttrWA, AttrWARow, sizeof(*AttrWA) * 4);
		memcpy(AttrWB, AttrWBRow, sizeof(*AttrWB) * 4);
		memcpy(AttrWC, AttrWCRow, sizeof(*AttrWC) * 4);

		unsigned *Pixels = Row;
		float *Depths = DepthRow;
		for(fxd_24_8 X = MinX; X <= MaxX; X += FXD_ONE){
			unsigned Pixel = *Pixels;
			float NewDepth = (DepthA + DepthB + DepthC);
			float Depth = *Depths;
			

			float fColor[4] = {0};
			fColor[0] = AttrWA[0] + AttrWB[0] + AttrWC[0];
			fColor[1] = AttrWA[1] + AttrWB[1] + AttrWC[1];
			fColor[2] = AttrWA[2] + AttrWB[2] + AttrWC[2];
			fColor[3] = AttrWA[3] + AttrWB[3] + AttrWC[3];

			unsigned AttrColor = Float4ToARGB(fColor);
			
			Pixel = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? AttrColor : Pixel;
			Depth = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? NewDepth : Depth;
			*Depths = Depth;
			*Pixels = Pixel;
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



			DepthA += DepthAInc;
			DepthC += DepthBInc;
			DepthB += DepthCInc;

			Pixels++;
			Depths++;
		}
		Row += Target->Width;
		DepthRow += DepthBuffer->Width;
		W0Row += RowInc0;
		W1Row += RowInc1;
		W2Row += RowInc2;


		AttrWARow[0] += AttrARowInc[0];
		AttrWARow[1] += AttrARowInc[1];
		AttrWARow[2] += AttrARowInc[2];
		AttrWARow[3] += AttrARowInc[3];
		AttrWBRow[0] += AttrBRowInc[0];
		AttrWBRow[1] += AttrBRowInc[1];
		AttrWBRow[2] += AttrBRowInc[2];
		AttrWBRow[3] += AttrBRowInc[3];
		AttrWCRow[0] += AttrCRowInc[0];
		AttrWCRow[1] += AttrCRowInc[1];
		AttrWCRow[2] += AttrCRowInc[2];
		AttrWCRow[3] += AttrCRowInc[3];

		DepthARow += DepthARowInc;
		DepthCRow += DepthBRowInc;
		DepthBRow += DepthCRowInc;
	}
}

internal void fxd_RasterizeTri2(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	struct DepthBuffer *DepthBuffer
){
	//Perspective Correct interpolation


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

	fxd_24_8 Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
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

	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	fxd_24_8 Bias0 = fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias1 = fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias2 = fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN;

	fxd_24_8 W0Row = fxd_TriOrientationS(AX, AY, BX, BY, PX, PY);
	fxd_24_8 W1Row = fxd_TriOrientationS(BX, BY, CX, CY, PX, PY);
	fxd_24_8 W2Row = fxd_TriOrientationS(AX, AY, PX, PY, CX, CY);

	
	//Setup Barycentric Interpolation
	float BaryW0Row = FxdToFloat(W0Row) / FxdToFloat(Area);
	float BaryW1Row = FxdToFloat(W1Row) / FxdToFloat(Area);
	float BaryW2Row = FxdToFloat(W2Row) / FxdToFloat(Area);

	float BaryInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float BaryInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float BaryInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float BaryRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float BaryRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float BaryRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	float BaryARow = BaryW1Row;
	float BaryBRow = BaryW2Row;
	float BaryCRow = BaryW0Row;

	float BaryAInc = BaryInc1;
	float BaryBInc = BaryInc2;
	float BaryCInc = BaryInc0;

	float BaryARowInc = BaryRowInc1;
	float BaryBRowInc = BaryRowInc2;
	float BaryCRowInc = BaryRowInc0;


	W0Row += Bias0;
	W1Row += Bias1;
	W2Row += Bias2;
	
	int OffsetY = FxdToIntF(PY);
	int OffsetX = FxdToIntF(PX);
	unsigned *Row = Target->Data + OffsetY * Target->Width + OffsetX;
	float *DepthRow = DepthBuffer->Data + OffsetY * DepthBuffer->Width + OffsetX;
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		fxd_24_8 W0 = W0Row;
		fxd_24_8 W1 = W1Row;
		fxd_24_8 W2 = W2Row;

		

		float BaryA = BaryARow;
		float BaryB = BaryBRow;
		float BaryC = BaryCRow;

	
		
		unsigned *Pixels = Row;
		float *Depths = DepthRow;
		for(fxd_24_8 X = MinX; X <= MaxX; X += FXD_ONE){
			unsigned Pixel = *Pixels;
			
			
			float z = 1.0f / (BaryA * AW + BaryB * BW + BaryC * CW);
			float NewDepth = BaryA * AZ * AW * z + BaryB * BZ * BW * z + BaryC * CZ  * CW * z;
			
			float fColor[4] = {0};
			fColor[0] = (AttrA[0] * AW) * BaryA * z + (AttrB[0] * BW) * BaryB * z + (AttrC[0] * CW) * BaryC * z;
			fColor[1] = (AttrA[1] * AW) * BaryA * z + (AttrB[1] * BW) * BaryB * z + (AttrC[1] * CW) * BaryC * z;
			fColor[2] = (AttrA[2] * AW) * BaryA * z + (AttrB[2] * BW) * BaryB * z + (AttrC[2] * CW) * BaryC * z;
			fColor[3] = (AttrA[3] * AW) * BaryA * z + (AttrB[3] * BW) * BaryB * z + (AttrC[3] * CW) * BaryC * z;
			
			Assert((BaryA + BaryB + BaryC) <= 1.05f);
			unsigned AttrColor = Float4ToARGB(fColor);
			float Depth = *Depths;
			if((W0 | W1 | W2) >= 0){

				Pixel = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? AttrColor : Pixel;
				Depth = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? NewDepth : Depth;
			}
			
			*Depths = Depth;
			*Pixels = Pixel;
			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;




			BaryA += BaryAInc;
			BaryB += BaryBInc;
			BaryC += BaryCInc;

			Pixels++;
			Depths++;
		}
		Row += Target->Width;
		DepthRow += DepthBuffer->Width;
		W0Row += RowInc0;
		W1Row += RowInc1;
		W2Row += RowInc2;



		BaryARow += BaryARowInc;
		BaryBRow += BaryBRowInc;
		BaryCRow += BaryCRowInc;
	}
}
internal void fxd_RasterizeTri3(struct RenderTarget *Target,
	fxd_24_8 _AX, fxd_24_8 _AY, fxd_24_8 _AZ, fxd_24_8 _AW, float *_AttrA,
	fxd_24_8 _BX, fxd_24_8 _BY, fxd_24_8 _BZ, fxd_24_8 _BW, float *_AttrB,
	fxd_24_8 _CX, fxd_24_8 _CY, fxd_24_8 _CZ, fxd_24_8 _CW, float *_AttrC,
	struct DepthBuffer *DepthBuffer
){
	//Alpha Blending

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

	fxd_24_8 Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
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

	fxd_24_8 PX = MinX;
	fxd_24_8 PY = MinY;

	fxd_24_8 Bias0 = fxd_TestTopLeftRule(BX, BY, AX, AY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias1 = fxd_TestTopLeftRule(CX, CY, BX, BY) ? 0 : -FXD_FRAC_MIN;
	fxd_24_8 Bias2 = fxd_TestTopLeftRule(AX, AY, CX, CY) ? 0 : -FXD_FRAC_MIN;

	fxd_24_8 W0Row = fxd_TriOrientationS(AX, AY, BX, BY, PX, PY);
	fxd_24_8 W1Row = fxd_TriOrientationS(BX, BY, CX, CY, PX, PY);
	fxd_24_8 W2Row = fxd_TriOrientationS(AX, AY, PX, PY, CX, CY);

	
	//Setup Barycentric Interpolation
	float BaryW0Row = FxdToFloat(W0Row) / FxdToFloat(Area);
	float BaryW1Row = FxdToFloat(W1Row) / FxdToFloat(Area);
	float BaryW2Row = FxdToFloat(W2Row) / FxdToFloat(Area);

	float BaryInc0 = FxdToFloat(Inc0) / FxdToFloat(Area);
	float BaryInc1 = FxdToFloat(Inc1) / FxdToFloat(Area);
	float BaryInc2 = FxdToFloat(Inc2) / FxdToFloat(Area);

	float BaryRowInc0 = FxdToFloat(RowInc0) / FxdToFloat(Area);
	float BaryRowInc1 = FxdToFloat(RowInc1) / FxdToFloat(Area);
	float BaryRowInc2 = FxdToFloat(RowInc2) / FxdToFloat(Area);

	float BaryARow = BaryW1Row;
	float BaryBRow = BaryW2Row;
	float BaryCRow = BaryW0Row;

	float BaryAInc = BaryInc1;
	float BaryBInc = BaryInc2;
	float BaryCInc = BaryInc0;

	float BaryARowInc = BaryRowInc1;
	float BaryBRowInc = BaryRowInc2;
	float BaryCRowInc = BaryRowInc0;


	W0Row += Bias0;
	W1Row += Bias1;
	W2Row += Bias2;
	
	int OffsetY = FxdToIntF(PY);
	int OffsetX = FxdToIntF(PX);
	unsigned *Row = Target->Data + OffsetY * Target->Width + OffsetX;
	float *DepthRow = DepthBuffer->Data + OffsetY * DepthBuffer->Width + OffsetX;
	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		fxd_24_8 W0 = W0Row;
		fxd_24_8 W1 = W1Row;
		fxd_24_8 W2 = W2Row;

		

		float BaryA = BaryARow;
		float BaryB = BaryBRow;
		float BaryC = BaryCRow;

	
		
		unsigned *Pixels = Row;
		float *Depths = DepthRow;
		for(fxd_24_8 X = MinX; X <= MaxX; X += FXD_ONE){
			
			
			float z = 1.0f / (BaryA * AW + BaryB * BW + BaryC * CW);
			float NewDepth = BaryA * AZ * AW * z + BaryB * BZ * BW * z + BaryC * CZ  * CW * z;
			
			float fColor[4] = {0};
			fColor[0] = (AttrA[0] * AW) * BaryA * z + (AttrB[0] * BW) * BaryB * z + (AttrC[0] * CW) * BaryC * z;
			fColor[1] = (AttrA[1] * AW) * BaryA * z + (AttrB[1] * BW) * BaryB * z + (AttrC[1] * CW) * BaryC * z;
			fColor[2] = (AttrA[2] * AW) * BaryA * z + (AttrB[2] * BW) * BaryB * z + (AttrC[2] * CW) * BaryC * z;
			fColor[3] = (AttrA[3] * AW) * BaryA * z + (AttrB[3] * BW) * BaryB * z + (AttrC[3] * CW) * BaryC * z;
			Assert((BaryA + BaryB + BaryC) <= 1.05f);
			unsigned AttrColor = Float4ToARGB(fColor);

			unsigned TmpPixel = *Pixels;
			unsigned short OldColors[4];
			OldColors[0] = (unsigned short)((TmpPixel >> 24) & 0xff);
			OldColors[1] = (unsigned short)((TmpPixel >> 16) & 0xff);
			OldColors[2] = (unsigned short)((TmpPixel >> 8) & 0xff);
			OldColors[3] = (unsigned short)((TmpPixel >> 0) & 0xff);



			unsigned short NewColors[4];
			NewColors[0] = (unsigned short)((AttrColor >> 24) & 0xff);
			NewColors[1] = (unsigned short)((AttrColor >> 16) & 0xff);
			NewColors[2] = (unsigned short)((AttrColor >> 8) & 0xff);
			NewColors[3] = (unsigned short)((AttrColor >> 0) & 0xff);



			OldColors[1] *= (255 - NewColors[0]); NewColors[1] *= NewColors[0];
			OldColors[2] *= (255 - NewColors[0]); NewColors[2] *= NewColors[0];
			OldColors[3] *= (255 - NewColors[0]); NewColors[3] *= NewColors[0];
			OldColors[0] *= (255 - NewColors[0]); NewColors[0] *= NewColors[0];

			NewColors[0] /= 255; OldColors[0] /= 255;
			NewColors[1] /= 255; OldColors[1] /= 255;
			NewColors[2] /= 255; OldColors[2] /= 255;
			NewColors[3] /= 255; OldColors[3] /= 255;

			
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
			BlendedColor |= (unsigned char)NewColors[2] << 8;
			BlendedColor |= (unsigned char)NewColors[3] << 0;









			float Depth = *Depths;
			if((W0 | W1 | W2) >= 0){

				TmpPixel = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? BlendedColor : TmpPixel;
				Depth = ((W0 | W1 | W2) >= 0 && NewDepth <= Depth) ? NewDepth : Depth;
			}
			
			*Depths = Depth;
			*Pixels = TmpPixel;
			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;




			BaryA += BaryAInc;
			BaryB += BaryBInc;
			BaryC += BaryCInc;

			Pixels++;
			Depths++;
		}
		Row += Target->Width;
		DepthRow += DepthBuffer->Width;
		W0Row += RowInc0;
		W1Row += RowInc1;
		W2Row += RowInc2;



		BaryARow += BaryARowInc;
		BaryBRow += BaryBRowInc;
		BaryCRow += BaryCRowInc;
	}
}






