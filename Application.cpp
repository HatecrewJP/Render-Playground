#include <stdio.h>
#include <memory.h>
#include <float.h>

#include "Application.h"

global struct IDebugContext *GlobalDebugCTX;

#define PERSPECTIVE_CORRECT 1

struct Viewport{
	float TopLeftX, TopLeftY;
	float Width, Height;
	float MinDepth, MaxDepth;
};

struct RGBA{
	union{
		struct{
			float R, G, B, A;
		}c;
		float arr[4];
	};
};


struct RenderTarget{
	unsigned *Data;
	int Width;
	int Height;
};

struct DepthBuffer{
	float *Data;
	int Width;
	int Height;
};



internal inline void SetPixel(struct RenderTarget *Target, int X, int Y, unsigned Color){
	//Assumes that the point is valid
	//Pixel center is at 0,0
	unsigned *Pixel = Target->Data + Y * Target->Width + X;
	*Pixel = Color;
}


#include "fxd_tri.h"
#include "fxd_tri_sse.h"
#include "fxd_tri_avx.h"
#include "line.h"
#include "RasterMisc.h"

struct Vertex{
	float X, Y, Z, W;
	union{
		struct{
			float R, G, B, A;
		}Color;
		float ColorArr[4];
		float R, G, B, A;
	};
};

struct Triangle{
	Vertex Vertices[3];
};


struct fxd_Vertex{
	fxd_24_8 X, Y, Z, W;
	union{
		struct{
			float R, G, B, A;
		}Color;
		float ColorArr[4];
		float R, G, B, A;
	};
	
};



internal void DrawTriangleList(struct RenderTarget *Target,struct Triangle *TriList, int TriCount, struct Viewport Viewport,
	struct DepthBuffer *DepthBuffer)
{
	for(int i = 0; i < TriCount; i++){
		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &TriList[i].Vertices[0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &TriList[i].Vertices[1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &TriList[i].Vertices[2].Color, sizeof(V3.Color));

		Assert(TriList[i].Vertices[0].W != 0.0f);
		Assert(TriList[i].Vertices[1].W != 0.0f);
		Assert(TriList[i].Vertices[2].W != 0.0f);

		V1.X = FloatToFxd(TriList[i].Vertices[0].X) + FloatToFxd(Viewport.Width * 0.5f);
		V2.X = FloatToFxd(TriList[i].Vertices[1].X) + FloatToFxd(Viewport.Width * 0.5f);
		V3.X = FloatToFxd(TriList[i].Vertices[2].X) + FloatToFxd(Viewport.Width * 0.5f);

		V1.Y = FloatToFxd(TriList[i].Vertices[0].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V2.Y = FloatToFxd(TriList[i].Vertices[1].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V3.Y = FloatToFxd(TriList[i].Vertices[2].Y) + FloatToFxd(Viewport.Height * 0.5f);

		V1.Z = FloatToFxd(TriList[i].Vertices[0].Z);
		V2.Z = FloatToFxd(TriList[i].Vertices[1].Z);
		V3.Z = FloatToFxd(TriList[i].Vertices[2].Z);


		V1.W = FloatToFxd(TriList[i].Vertices[0].W);
		V2.W = FloatToFxd(TriList[i].Vertices[1].W);
		V3.W = FloatToFxd(TriList[i].Vertices[2].W);
		fxd_RasterizeTri(Target,
			V1.X, V1.Y, V1.Z, V1.W, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.W, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.W, V3.ColorArr,
			DepthBuffer);
	}
}

internal void DrawIndexedTriangleList(struct RenderTarget *Target, struct Triangle *TriList, int TriCount, struct Viewport Viewport,
	struct DepthBuffer *DepthBuffer){
	for(int i = 0; i <TriCount ; i++){
		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &TriList[i].Vertices[0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &TriList[i].Vertices[1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &TriList[i].Vertices[2].Color, sizeof(V3.Color));

		Assert(TriList[i].Vertices[0].W != 0.0f);
		Assert(TriList[i].Vertices[1].W != 0.0f);
		Assert(TriList[i].Vertices[2].W != 0.0f);



		V1.X = FloatToFxd(TriList[i].Vertices[0].X) + FloatToFxd(Viewport.Width * 0.5f);
		V2.X = FloatToFxd(TriList[i].Vertices[1].X) + FloatToFxd(Viewport.Width * 0.5f);
		V3.X = FloatToFxd(TriList[i].Vertices[2].X) + FloatToFxd(Viewport.Width * 0.5f);

		V1.Y = FloatToFxd(TriList[i].Vertices[0].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V2.Y = FloatToFxd(TriList[i].Vertices[1].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V3.Y = FloatToFxd(TriList[i].Vertices[2].Y) + FloatToFxd(Viewport.Height * 0.5f);

		V1.Z = FloatToFxd(TriList[i].Vertices[0].Z);
		V2.Z = FloatToFxd(TriList[i].Vertices[1].Z);
		V3.Z = FloatToFxd(TriList[i].Vertices[2].Z);
		

		V1.W = FloatToFxd(TriList[i].Vertices[0].W);
		V2.W = FloatToFxd(TriList[i].Vertices[1].W);
		V3.W = FloatToFxd(TriList[i].Vertices[2].W);


		long long TS1, TS2;
		float TimeElapsed;
	

		TS1 = GlobalDebugCTX->GetTime();
#if PERSPECTIVE_CORRECT
		fxd_RasterizeTri2(Target,
			V1.X, V1.Y, V1.Z, V1.W, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.W, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.W, V3.ColorArr,
			DepthBuffer);
#else
		fxd_RasterizeTri(Buffer,
			V1.X, V1.Y, V1.Z, V1.W, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.W, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.W, V3.ColorArr,
			DepthBuffer, DepthWidth, DepthHeight);
#endif
		TS2 = GlobalDebugCTX->GetTime();
		TimeElapsed = (float)((TS2 - TS1) * 1000) / (float)GlobalDebugCTX->PerfCountFrequency;
		printf("Scalar: %f ms\n", TimeElapsed);

		
	}
}
internal void DrawIndexedTriangleListSSE(struct RenderTarget *Target, struct Triangle *TriList, int TriCount, struct Viewport Viewport,
	struct DepthBuffer *DepthBuffer){
	for(int i = 0; i < TriCount; i++){
		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &TriList[i].Vertices[0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &TriList[i].Vertices[1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &TriList[i].Vertices[2].Color, sizeof(V3.Color));

		Assert(TriList[i].Vertices[0].W != 0.0f);
		Assert(TriList[i].Vertices[1].W != 0.0f);
		Assert(TriList[i].Vertices[2].W != 0.0f);



		V1.X = FloatToFxd(TriList[i].Vertices[0].X) + FloatToFxd(Viewport.Width * 0.5f);
		V2.X = FloatToFxd(TriList[i].Vertices[1].X) + FloatToFxd(Viewport.Width * 0.5f);
		V3.X = FloatToFxd(TriList[i].Vertices[2].X) + FloatToFxd(Viewport.Width * 0.5f);

		V1.Y = FloatToFxd(TriList[i].Vertices[0].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V2.Y = FloatToFxd(TriList[i].Vertices[1].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V3.Y = FloatToFxd(TriList[i].Vertices[2].Y) + FloatToFxd(Viewport.Height * 0.5f);

		V1.Z = FloatToFxd(TriList[i].Vertices[0].Z);
		V2.Z = FloatToFxd(TriList[i].Vertices[1].Z);
		V3.Z = FloatToFxd(TriList[i].Vertices[2].Z);


		V1.W = FloatToFxd(TriList[i].Vertices[0].W);
		V2.W = FloatToFxd(TriList[i].Vertices[1].W);
		V3.W = FloatToFxd(TriList[i].Vertices[2].W);


		long long TS1, TS2;
		float TimeElapsed;
		
		

		TS1 = GlobalDebugCTX->GetTime();
#if PERSPECTIVE_CORRECT
		fxd_RasterizeTriSSE2(Target,
			V1.X, V1.Y, V1.Z, V1.W, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.W, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.W, V3.ColorArr,
			DepthBuffer);
#else

		fxd_RasterizeTriSSE(Buffer,
			V1.X, V1.Y, V1.ColorArr,
			V2.X, V2.Y, V2.ColorArr,
			V3.X, V3.Y, V3.ColorArr);
#endif

		TS2 = GlobalDebugCTX->GetTime();
		TimeElapsed = (float)((TS2 - TS1) * 1000) / (float)GlobalDebugCTX->PerfCountFrequency;
		printf("SSE: %f ms\n", TimeElapsed);

	}
}
internal void DrawIndexedTriangleListAVX(struct RenderTarget *Target, Triangle *TriList, int TriCount, struct Viewport Viewport,
	struct DepthBuffer *DepthBuffer){
	for(int i = 0; i < TriCount; i++){
		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &TriList[i].Vertices[0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &TriList[i].Vertices[1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &TriList[i].Vertices[2].Color, sizeof(V3.Color));

		Assert(TriList[i].Vertices[0].W != 0.0f);
		Assert(TriList[i].Vertices[1].W != 0.0f);
		Assert(TriList[i].Vertices[2].W != 0.0f);



		V1.X = FloatToFxd(TriList[i].Vertices[0].X) + FloatToFxd(Viewport.Width * 0.5f);
		V2.X = FloatToFxd(TriList[i].Vertices[1].X) + FloatToFxd(Viewport.Width * 0.5f);
		V3.X = FloatToFxd(TriList[i].Vertices[2].X) + FloatToFxd(Viewport.Width * 0.5f);

		V1.Y = FloatToFxd(TriList[i].Vertices[0].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V2.Y = FloatToFxd(TriList[i].Vertices[1].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V3.Y = FloatToFxd(TriList[i].Vertices[2].Y) + FloatToFxd(Viewport.Height * 0.5f);

		V1.Z = FloatToFxd(TriList[i].Vertices[0].Z);
		V2.Z = FloatToFxd(TriList[i].Vertices[1].Z);
		V3.Z = FloatToFxd(TriList[i].Vertices[2].Z);


		V1.W = FloatToFxd(TriList[i].Vertices[0].W);
		V2.W = FloatToFxd(TriList[i].Vertices[1].W);
		V3.W = FloatToFxd(TriList[i].Vertices[2].W);


		long long TS1, TS2;
		float TimeElapsed;



		TS1 = GlobalDebugCTX->GetTime();
#if PERSPECTIVE_CORRECT
		fxd_RasterizeTriAVX2(Target,
			V1.X, V1.Y, V1.Z, V1.W, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.W, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.W, V3.ColorArr,
			DepthBuffer);
#else

		fxd_RasterizeTriAVX(Buffer,
			V1.X, V1.Y, V1.ColorArr,
			V2.X, V2.Y, V2.ColorArr,
			V3.X, V3.Y, V3.ColorArr);
#endif

		TS2 = GlobalDebugCTX->GetTime();
		TimeElapsed = (float)((TS2 - TS1) * 1000) / (float)GlobalDebugCTX->PerfCountFrequency;
		printf("AVX: %f ms\n", TimeElapsed);

	}
}


internal Vertex PerspectiveDivide(Vertex *v){
	Vertex *Res = v;
	Res->X =  v->X / v->W;
	Res->Y =  v->Y / v->W;
	Res->Z =  v->Z / v->W;
	Res->W =  1.0f / v->W;


	return *Res;
}

internal Vertex ViewportScale(struct Viewport Viewport, Vertex *v){
	Vertex *Res = v;
	Res->X = (v->X + 1) * Viewport.Width * 0.5f + Viewport.TopLeftX;
	Res->Y = (1 - v->Y) * Viewport.Height * 0.5f + Viewport.TopLeftY;
	Res->Z = Viewport.MinDepth + v->Z * (Viewport.MaxDepth - Viewport.MinDepth);
	return *Res;
}


internal void ScaleVertexList(struct Vertex *Vertices, int VertexCount, float ScaleX, float ScaleY, float ScaleZ){
	for(int i = 0; i < VertexCount; i++){
		Vertices[i].X *= ScaleX;
		Vertices[i].Y *= ScaleY;
		Vertices[i].Z *= ScaleZ;
	}
}


internal Vertex Clip(Vertex *v){
	Vertex *Res = v;
	//TODO Clipping
	Assert(0.0f < Res->W);
	Assert(-v->W <= Res->X && Res->X <=  v->W);
	Assert(-v->W <= Res->Y && Res->Y <=  v->W);
	Assert(0.0f <= Res->Z && Res->Z <= v->W);
	return *Res;
}

RENDER_FRAME(RenderFrame){
	int &Init = *(int*)MemBuffer;
	*EnableFrameTime = 1;
	GlobalDebugCTX = DebugCTX;
	Assert(Buffer);
	Assert(Buffer->Data);
	if(Input->KeyR){
		Init = 0;
	}
	
	if(!Init){

		Init++;
	}
	struct RenderTarget RenderTarget;
	RenderTarget.Data = Buffer->Data;
	RenderTarget.Width = Buffer->Width;
	RenderTarget.Height = Buffer->Height;

	struct DepthBuffer DepthBuffer;
	DepthBuffer.Width = RenderTarget.Width;
	DepthBuffer.Height = RenderTarget.Height;
	DepthBuffer.Data = (float*)MemBuffer + 32;



	Viewport Viewport;
	Viewport.TopLeftX = (float)-(RenderTarget.Width / 2);
	Viewport.TopLeftY = (float)-(RenderTarget.Height / 2);
	Viewport.Width = (float)RenderTarget.Width;
	Viewport.Height = (float)RenderTarget.Height;
	Viewport.MinDepth = 1.0f;
	Viewport.MaxDepth = 0.0f;

	


	static float delta = 1.0f;
	if(Input->KeyDown){
		delta -= 0.1f;
		if(delta <= 1.0f) delta = 1.0f;
	}
	if(Input->KeyUp){
		delta += 0.1f;
		
	}

	static float delta2 = 0.2f;
	if(Input->KeyLeft){
		delta2 -= 0.1f;
		if(delta2 <= 1.0f) delta = 1.0f;
	}
	if(Input->KeyRight){
		delta2 += 0.1f;
	}
	struct RGBA BackgroundColor = {160.0f, 160.0f, 160.0f, 255.0f};
	SetBackgroundColorAVX(&RenderTarget, BackgroundColor);

	
	struct Vertex Vertices[] = {
		-0.5f,  0.5f,  1.0f,  2.0f, { 255.0f,    0.0f,   0.0f,  50.f},
		-0.5f, -0.5f,  1.0f,  2.0f, { 255.0f,    0.0f,   0.0f,  50.f},
		 0.5f,  0.5f,  1.0f,  2.0f, {    0.0f,    0.0f,   0.0f, 50.f},
		 0.5f, -0.5f,  1.0f,  2.0f, {    0.0f, 255.0f,   0.0f,  50.f},

		-1.0f ,  1.0f, 1.0f, delta, {   0.0f,    0.0f, 255.0f, 255.f},
		-1.0f , -1.0f, 1.0f, delta, {   0.0f,    0.0f, 255.0f, 255.f},
		 1.0f ,  1.0f, 1.0f, 1.0f ,  { 255.0f,    0.0f,   0.0f, 255.f},
		 1.0f , -1.0f, 1.0f, 1.0f ,  { 255.0f,    0.0f,   0.0f, 255.f},
	};

	int Indices[] = {
		//0,1,2,
		//1,3,2,

		4,5,6,
		5,7,6

	};

	Triangle TriList[ArrayCount(Indices) / 3];

	for(int i = 0; i < ArrayCount(TriList); i++){
		int I0, I1, I2;
		I0 = Indices[3 * i + 0];
		I1 = Indices[3 * i + 1];
		I2 = Indices[3 * i + 2];

		Vertex V0, V1, V2;
		V0 = Vertices[I0];
		V1 = Vertices[I1];
		V2 = Vertices[I2];
		
		TriList[i] = {V0, V1, V2};
	}

	Triangle TriStack[64] = {0};
	int TriCount = 0;

	for(int i = 0; i < ArrayCount(TriList); i++){
		Triangle *Tri = &TriList[i];
		Clip(&Tri->Vertices[0]);
		Clip(&Tri->Vertices[1]);
		Clip(&Tri->Vertices[2]);
	}
	for(int i = 0; i < ArrayCount(TriList); i++){
		Triangle *Tri = &TriList[i];
		PerspectiveDivide(&Tri->Vertices[0]);
		PerspectiveDivide(&Tri->Vertices[1]);
		PerspectiveDivide(&Tri->Vertices[2]);
	}
	for(int i = 0; i < ArrayCount(TriList); i++){
		Triangle *Tri = &TriList[i];
		ViewportScale(Viewport, &Tri->Vertices[0]);
		ViewportScale(Viewport, &Tri->Vertices[1]);
		ViewportScale(Viewport, &Tri->Vertices[2]);
	}
	

	


	for(int i = 0; i < DepthBuffer.Width * DepthBuffer.Height; i++){
		DepthBuffer.Data[i] = INFINITY;
	}
	DrawIndexedTriangleListAVX(&RenderTarget, TriList, ArrayCount(TriList), Viewport, &DepthBuffer);

	printf("\n");
	


	//for(int y = 0; y < DepthBuffer.Height; y++){
	//	for(int x = 0; x < DepthBuffer.Width; x++){
	//		if(DepthBuffer.Data[x + y * DepthBuffer.Width] == INFINITY) continue;
	//		unsigned Color = Buffer->Data[x + y * Buffer->Width];
	//		byte R = (Color >> 16) & 0xff;
	//		byte G = (Color >>  8) & 0xff;
	//		byte B = (Color >>  0) & 0xff;
	//		byte A = (Color >> 24) & 0xff;
	//		
	//		R = (A * R) / (byte)0xff + ((byte)0xff - A) * (byte)0xa0 / (byte)0xff;
	//		G = (A * G) / (byte)0xff + ((byte)0xff - A) * (byte)0xa0 / (byte)0xff;
	//		B = (A * B) / (byte)0xff + ((byte)0xff - A) * (byte)0xa0 / (byte)0xff;
	//
	//
	//		Color = 0;
	//		Color |= (R << 16);
	//		Color |= (G <<  8);
	//		Color |= (B <<  0);
	//		Color |= (0xff << 24);
	//
	//		Buffer->Data[x + y * Buffer->Width] = Color;
	//	}
	//}


}



