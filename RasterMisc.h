#pragma once
#include "Application.h"






internal void SetBackgroundColor(IScreenBuffer *Buffer, unsigned BackgroundColor){
	unsigned *Pixels = Buffer->Data;
	for(int i = 0; i < (Buffer->Width * Buffer->Height); i++){
		*Pixels = BackgroundColor;
		Pixels++;
	}
}

internal void SetBackgroundColorSSE(IScreenBuffer *Buffer, unsigned BackgroundColor){
	__m128i *PixelsV = (__m128i *)Buffer->Data;
	__m128i BackgroundColorV = _mm_set1_epi32(BackgroundColor);

	int IterationCount = (Buffer->Width * Buffer->Height);
	int i = 0;
	for(; i < (IterationCount & ~3); i += 4){
		memcpy(PixelsV, &BackgroundColorV, sizeof(BackgroundColorV));
		PixelsV++;
	}
	unsigned *Pixels = Buffer->Data;
	while(i < IterationCount){
		*Pixels = BackgroundColor;
		i++;
	}
}

internal void SetBackgroundColorAVX(IScreenBuffer *Buffer, unsigned BackgroundColor){
	__m256i *PixelsV = (__m256i *)Buffer->Data;
	__m256i BackgroundColorV = _mm256_set1_epi32(BackgroundColor);

	int IterationCount = (Buffer->Width * Buffer->Height);
	int i = 0;
	for(; i < (IterationCount & ~7); i += 8){
		memcpy(PixelsV, &BackgroundColorV, sizeof(BackgroundColorV));
		PixelsV++;
	}
	unsigned *Pixels = Buffer->Data;
	while(i < IterationCount){
		*Pixels = BackgroundColor;
		i++;
	}
}

internal void fxd_RasterizeRectangle(IScreenBuffer *Buffer,
	fxd_24_8 Left, fxd_24_8 Top,
	fxd_24_8 Right, fxd_24_8 Bottom,
	unsigned Color){
	fxd_24_8 MinX = fxd_Round(Left - FXD_HALF) + FXD_HALF;
	fxd_24_8 MinY = fxd_Round(Top - FXD_HALF) + FXD_HALF;
	fxd_24_8 MaxX = fxd_Round(Right - FXD_HALF) + FXD_HALF;
	fxd_24_8 MaxY = fxd_Round(Bottom - FXD_HALF) + FXD_HALF;

	if(MinX < FXD_HALF){
		MinX = FXD_HALF;
	}
	if(MinY < FXD_HALF){
		MinY = FXD_HALF;
	}
	if(MaxX >= IntToFxd(Buffer->Width)){
		MaxX = IntToFxd(Buffer->Width);
	}
	if(MaxY >= IntToFxd(Buffer->Height)){
		MaxY = IntToFxd(Buffer->Height);
	}
	unsigned *Row = Buffer->Data + FxdToIntF(MinY) * Buffer->Width + FxdToIntR(MinX);
	for(fxd_24_8 Y = MinY; Y < MaxY; Y += FXD_ONE){
		unsigned *Pixels = Row;
		for(fxd_24_8 X = MinX; X < MaxX; X += FXD_ONE){
			*Pixels = Color;
			Pixels++;
		}
		Row += Buffer->Width;
	}
}




/*internal void fxd_DrawQuad(IScreenBuffer *Buffer,
	fxd_24_8 X1, fxd_24_8 Y1, fxd_24_8 Z1, float *Attr1,
	fxd_24_8 X2, fxd_24_8 Y2, fxd_24_8 Z2, float *Attr2,
	fxd_24_8 X3, fxd_24_8 Y3, fxd_24_8 Z3, float *Attr3,
	fxd_24_8 X4, fxd_24_8 Y4, fxd_24_8 Z4, float *Attr4
){
	//Diagonal is 2-4
	fxd_RasterizeTri(Buffer, X1, Y1, Z1, Attr1, X2, Y2, Z2,Attr2, X4, Y4, Z4, Attr4);
	fxd_RasterizeTri(Buffer, X3, Y3, Z3, Attr3, X4, Y4, Z4,Attr4, X2, Y2, Z2, Attr2);
}*/

internal void fxd_DrawQuadSSE(IScreenBuffer *Buffer,
	fxd_24_8 X1, fxd_24_8 Y1, float *Attr1,
	fxd_24_8 X2, fxd_24_8 Y2, float *Attr2,
	fxd_24_8 X3, fxd_24_8 Y3, float *Attr3,
	fxd_24_8 X4, fxd_24_8 Y4, float *Attr4
){
	//Diagonal is 2-4
	fxd_RasterizeTriSSE(Buffer, X1, Y1, Attr1, X2, Y2, Attr2, X4, Y4, Attr4);
	fxd_RasterizeTriSSE(Buffer, X2, Y2, Attr2, X3, Y3, Attr3, X4, Y4, Attr4);
}

internal void fxd_DrawQuadAVX(IScreenBuffer *Buffer,
	fxd_24_8 X1, fxd_24_8 Y1, float *Attr1,
	fxd_24_8 X2, fxd_24_8 Y2, float *Attr2,
	fxd_24_8 X3, fxd_24_8 Y3, float *Attr3,
	fxd_24_8 X4, fxd_24_8 Y4, float *Attr4
){
	//Diagonal is 2-4
	fxd_RasterizeTriAVX(Buffer, X1, Y1, Attr1, X2, Y2, Attr2, X4, Y4, Attr4);
	fxd_RasterizeTriAVX(Buffer, X2, Y2, Attr2, X3, Y3, Attr3, X4, Y4, Attr4);
}



internal void fxd_DrawQuadOutline(IScreenBuffer *Buffer,
	fxd_24_8 X1, fxd_24_8 Y1,
	fxd_24_8 X2, fxd_24_8 Y2,
	fxd_24_8 X3, fxd_24_8 Y3,
	fxd_24_8 X4, fxd_24_8 Y4,
	unsigned Color){
	//Diagonal is 2-4
	fxd_BresenhamLine2(Buffer, X1, Y1, X2, Y2, Color);
	fxd_BresenhamLine2(Buffer, X2, Y2, X3, Y3, Color);
	fxd_BresenhamLine2(Buffer, X3, Y3, X4, Y4, Color);
	fxd_BresenhamLine2(Buffer, X4, Y4, X1, Y1, Color);
}


internal void RasterizeTriOutline(IScreenBuffer *Buffer,
	int AX, int AY,
	int BX, int BY,
	int CX, int CY,
	unsigned Color){
	BresenhamLine2(Buffer, AX, AY, BX, BY, Color);
	BresenhamLine2(Buffer, BX, BY, CX, CY, Color);
	BresenhamLine2(Buffer, CX, CY, AX, AY, Color);
}

internal void RasterizePoint(IScreenBuffer *Buffer,
	int X, int Y,
	unsigned Color){
	if(X >= 0 && X <= Buffer->Width && Y >= 0 && Y <= Buffer->Height){
		*(Buffer->Data + Y * Buffer->Width + X) = Color;
	}
}

internal void fxd_RasterizePoint(IScreenBuffer *Buffer,
	fxd_24_8 _X, fxd_24_8 _Y, float *Attr){
	fxd_24_8 X = FxdToIntF(_X - FXD_FRAC_MIN);
	fxd_24_8 Y = FxdToIntF(_Y - FXD_FRAC_MIN);
	if(X >= 0 && X <= Buffer->Width && Y >= 0 && Y <= Buffer->Height){
		*(Buffer->Data + Y * Buffer->Width + X) = Float4ToARGB(Attr);
	}
}



internal void fxd_RasterizePoint2(IScreenBuffer *Buffer,
	fxd_24_8 X, fxd_24_8 Y, float *Attr){
	fxd_24_8 TmpX = fxd_Floor(X - FXD_FRAC_MIN) + FXD_HALF;
	fxd_24_8 TmpY = fxd_Floor(Y - FXD_FRAC_MIN) + FXD_HALF;
	if(TmpX >= 0 && TmpX <= (IntToFxd(Buffer->Width) - FXD_HALF) && TmpY >= 0 && TmpY <= (IntToFxd(Buffer->Height) - FXD_HALF)){
		fxd_SetPixel(Buffer, TmpX, TmpY, Float4ToARGB(Attr));
	}
}

//internal void fxd_RasterizePoint3(IScreenBuffer *Buffer,
//	fxd_24_8 X, fxd_24_8 Y, fxd_24_8 Z,
//	float *fColor){
//	fxd_RasterizeTri(Buffer, X - FXD_HALF, Y - FXD_HALF, Z, fColor, X - FXD_HALF, Y + FXD_HALF, Z, fColor, X + FXD_HALF, Y - FXD_HALF, Z, fColor);
//	fxd_RasterizeTri(Buffer, X - FXD_HALF, Y + FXD_HALF, Z, fColor, X + FXD_HALF, Y + FXD_HALF, Z, fColor, X + FXD_HALF, Y - FXD_HALF, Z, fColor);
//}



internal void NaiveRasterizeCircleOutline(IScreenBuffer *Buffer,
	float X, float Y,
	float Radius, unsigned Color){
	Assert(Buffer);
	float Resolution = 0.0001f;
	unsigned *Pixels = Buffer->Data;

	for(float a = 0; a < 2 * PI; a += Resolution){

		float CurrentPosX = X + (float)RoundFloat((float)cos(a) * Radius);
		float CurrentPosY = Y + (float)RoundFloat((float)sin(a) * Radius);

		if(CurrentPosX >= Buffer->Width || CurrentPosY >= Buffer->Height){
			continue;
		}
		if(CurrentPosX < 0 || CurrentPosY < 0){
			continue;
		}
		int Index = (int)CurrentPosX + (int)CurrentPosY * Buffer->Width;
		Pixels[Index] = Color;
	}
}

internal void NaiveRasterizeQuadraticBezierCurve(IScreenBuffer *Buffer,
	float SX, float SY, //Start
	float EX, float EY, //End
	float CX, float CY, //Control Point
	unsigned Color){
	unsigned *Pixels = Buffer->Data;
	float Resolution = 0.0001f;

	for(float t = 0; t <= 1; t += Resolution){

		float CurrentPosX = RoundFloat((1 - t) * (1 - t) * SX + 2 * (1 - t) * t * CX + t * t * EX);
		float CurrentPosY = RoundFloat((1 - t) * (1 - t) * SY + 2 * (1 - t) * t * CY + t * t * EY);


		if(CurrentPosX >= Buffer->Width || CurrentPosY >= Buffer->Height){
			continue;
		}
		if(CurrentPosX < 0 || CurrentPosY < 0){
			continue;
		}

		int Index = (int)CurrentPosX + (int)CurrentPosY * Buffer->Width;
		Pixels[Index] = Color;
	}
}


internal void NaiveRasterizeCubicBezierCurve(IScreenBuffer *Buffer,
	float P0X, float P0Y,
	float P1X, float P1Y,
	float P2X, float P2Y,
	float P3X, float P3Y,
	unsigned Color){
	unsigned *Pixels = Buffer->Data;
	float Resolution = 0.0001f;
	for(float t = 0; t <= 1; t += Resolution){

		float CurrentPosX = RoundFloat(P0X + t * (-3 * P0X + 3 * P1X) + t * t * (3 * P0X - 6 * P1X + 3 * P2X) + t * t * t * (-P0X + 3 * P1X - 3 * P2X + P3X));
		float CurrentPosY = RoundFloat(P0Y + t * (-3 * P0Y + 3 * P1Y) + t * t * (3 * P0Y - 6 * P1Y + 3 * P2Y) + t * t * t * (-P0Y + 3 * P1Y - 3 * P2Y + P3Y));

		if(CurrentPosX >= Buffer->Width || CurrentPosY >= Buffer->Height){
			continue;
		}
		if(CurrentPosX < 0 || CurrentPosY < 0){
			continue;
		}

		int Index = (int)CurrentPosX + (int)CurrentPosY * Buffer->Width;
		Pixels[Index] = Color;
	}
}

internal void fxd_TriHalfPlanes(IScreenBuffer *Buffer,
	fxd_24_8 AX, fxd_24_8 AY,
	fxd_24_8 BX, fxd_24_8 BY,
	fxd_24_8 CX, fxd_24_8 CY){
	//Based on https://fgiesen.wordpress.com/2013/02/08/triangle-rasterization-in-practice/

	int Area = fxd_TriOrientationS(AX, AY, BX, BY, CX, CY);
	// Orientation < 0: Clockwise Orientation
	// Orientation == 0: Triangle with Area 0
	if(Area >= 0){
		return;
	}

	fxd_24_8 MinX = fxd_Floor(fxd_Min3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MinY = fxd_Floor(fxd_Min3(AY, BY, CY)) + FXD_HALF;
	fxd_24_8 MaxX = fxd_Floor(fxd_Max3(AX, BX, CX)) + FXD_HALF;
	fxd_24_8 MaxY = fxd_Floor(fxd_Max3(AY, BY, CY)) + FXD_HALF;

	fxd_24_8 Padding = IntToFxd(150);
	MinX -= Padding;
	MinY -= Padding;
	MaxX += Padding;
	MaxY += Padding;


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
	fxd_24_8 Inc0 = (AY - BY);
	fxd_24_8 Inc1 = (BY - CY);
	fxd_24_8 Inc2 = (CY - AY);

	fxd_24_8 RowInc0 = (BX - AX);
	fxd_24_8 RowInc1 = (CX - BX);
	fxd_24_8 RowInc2 = (AX - CX);

	fxd_24_8 PX = fxd_Floor(MinX) + FXD_HALF;
	fxd_24_8 PY = fxd_Floor(MinY) + FXD_HALF;

	fxd_24_8 Bias0 = fxd_TestTopLeftRule(AX, AY, BX, BY) ? 0 : FXD_FRAC_MIN;
	fxd_24_8 Bias1 = fxd_TestTopLeftRule(BX, BY, CX, CY) ? 0 : FXD_FRAC_MIN;
	fxd_24_8 Bias2 = fxd_TestTopLeftRule(CX, CY, AX, AY) ? 0 : FXD_FRAC_MIN;


	fxd_24_8 W0Row = fxd_TriOrientationS(AX, AY, BX, BY, PX, PY) + Bias0;
	fxd_24_8 W1Row = fxd_TriOrientationS(BX, BY, CX, CY, PX, PY) + Bias1;
	fxd_24_8 W2Row = fxd_TriOrientationS(AX, AY, PX, PY, CX, CY) + Bias2;

	for(fxd_24_8 Y = MinY; Y <= MaxY; Y += FXD_ONE){
		fxd_24_8 W0 = W0Row;
		fxd_24_8 W1 = W1Row;
		fxd_24_8 W2 = W2Row;
		for(fxd_24_8 X = MinX; X <= MaxX; X += FXD_ONE){
			//process Y-Down Counter-Clockwise tri as Y-Up clockwise triangle
			if((W0 | W1 | W2) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xff969696);
			} else if((W0 | W1 | (~W2 + 1)) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xffD164FC);
			} else if((W0 | (~W1 + 1) | W2) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xff6575FC);
			} else if(((~W0 + 1) | W1 | W2) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xff65FCAC);
			} else if(((~W0 + 1) | (~W1 + 1) | W2) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xfffbfc65);
			} else if(((~W0 + 1) | W1 | (~W2 + 1)) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xffFC8965);
			} else if((W0 | (~W1 + 1) | (~W2 + 1)) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xff36F533);
			} else if(((~W0 + 1) | (~W1 + 1) | (~W2 + 1)) >= 0){
				fxd_SetPixel(Buffer, X, Y, 0xffF63434);
			}
			W0 += Inc0;
			W1 += Inc1;
			W2 += Inc2;
		}
		W0Row += RowInc0;
		W1Row += RowInc1;
		W2Row += RowInc2;
	}
}