#include <stdio.h>
#include <memory.h>


#include "Application.h"

global struct IDebugContext *GlobalDebugCTX;

struct viewport{
	float TopLeftX, TopLeftY;
	float Width, Height;
	float MinDepth, MaxDepth;
};

internal inline void SetPixel(IScreenBuffer *Buffer, int X, int Y, unsigned Color){
	//Assumes that the point is valid
	//Pixel center is at 0,0
	unsigned *Pixel = Buffer->Data + Y * Buffer->Width + X;
	*Pixel = Color;
}


#include "fxd_tri.h"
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

internal void DrawTriangleList(IScreenBuffer *Buffer, Vertex *VertexList, int VertexCount){
	for(int i = 0; i < (VertexCount & ~2); i+=3){
		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color,&VertexList[i+0].Color,sizeof(V1.Color));
		memcpy(&V2.Color,&VertexList[i+1].Color,sizeof(V2.Color));
		memcpy(&V3.Color,&VertexList[i+2].Color,sizeof(V3.Color));

		V1.X = FloatToFxd(VertexList[i + 0].X);
		V2.X = FloatToFxd(VertexList[i + 1].X);
		V3.X = FloatToFxd(VertexList[i + 2].X);

		V1.Y = FloatToFxd(VertexList[i + 0].Y);
		V2.Y = FloatToFxd(VertexList[i + 1].Y);
		V3.Y = FloatToFxd(VertexList[i + 2].Y);
		fxd_RasterizeTri(Buffer,
			V1.X, V1.Y, V1.Z,V1.ColorArr,
			V2.X, V2.Y, V2.Z,V2.ColorArr,
			V3.X, V3.Y, V3.Z,V3.ColorArr);
	}
}

internal void DrawIndexedTriangleList(IScreenBuffer *Buffer, Vertex *VertexList, int VertexCount, int *Indices, int IndexCount, viewport Viewport){
	for(int i = 0; i < (IndexCount & ~2); i += 3){
		
		int I0, I1, I2;
		I0 = Indices[i + 0];
		I1 = Indices[i + 1];
		I2 = Indices[i + 2];

		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &VertexList[I0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &VertexList[I1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &VertexList[I2].Color, sizeof(V3.Color));

		Assert(VertexList[I0].Z != 0.0f);
		Assert(VertexList[I1].Z != 0.0f);
		Assert(VertexList[I2].Z != 0.0f);



		V1.X = FloatToFxd(VertexList[I0].X) + FloatToFxd(Viewport.Width * 0.5f);
		V2.X = FloatToFxd(VertexList[I1].X) + FloatToFxd(Viewport.Width * 0.5f);
		V3.X = FloatToFxd(VertexList[I2].X) + FloatToFxd(Viewport.Width * 0.5f);

		V1.Y = FloatToFxd(VertexList[I0].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V2.Y = FloatToFxd(VertexList[I1].Y) + FloatToFxd(Viewport.Height * 0.5f);
		V3.Y = FloatToFxd(VertexList[I2].Y) + FloatToFxd(Viewport.Height * 0.5f);

		V1.Z = FloatToFxd(VertexList[I0].Z);
		V2.Z = FloatToFxd(VertexList[I1].Z);
		V3.Z = FloatToFxd(VertexList[I2].Z);
		

		V1.W = FloatToFxd(VertexList[I0].W);
		V2.W = FloatToFxd(VertexList[I1].W);
		V3.W = FloatToFxd(VertexList[I2].W);



		
		
		fxd_RasterizeTri(Buffer,
			V1.X, V1.Y, V1.Z, V1.ColorArr,
			V2.X, V2.Y, V2.Z, V2.ColorArr,
			V3.X, V3.Y, V3.Z, V3.ColorArr);

		
	}
}
internal void DrawIndexedTriangleListSSE(IScreenBuffer *Buffer, Vertex *VertexList, int VertexCount, int *Indices, int IndexCount){
	for(int i = 0; i < (IndexCount & ~2); i += 3){
		int I0, I1, I2;
		I0 = Indices[i + 0];
		I1 = Indices[i + 1];
		I2 = Indices[i + 2];

		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &VertexList[I0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &VertexList[I1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &VertexList[I2].Color, sizeof(V3.Color));

		V1.X = FloatToFxd(VertexList[I0].X);
		V2.X = FloatToFxd(VertexList[I1].X);
		V3.X = FloatToFxd(VertexList[I2].X);

		V1.Y = FloatToFxd(VertexList[I0].Y);
		V2.Y = FloatToFxd(VertexList[I1].Y);
		V3.Y = FloatToFxd(VertexList[I2].Y);
		fxd_RasterizeTriSSE(Buffer,
			V1.X, V1.Y, V1.ColorArr,
			V2.X, V2.Y, V2.ColorArr,
			V3.X, V3.Y, V3.ColorArr);
	}
}
internal void DrawIndexedTriangleListAVX(IScreenBuffer *Buffer, Vertex *VertexList, int VertexCount, int *Indices, int IndexCount){
	for(int i = 0; i < (IndexCount & ~2); i += 3){
		int I0, I1, I2;
		I0 = Indices[i + 0];
		I1 = Indices[i + 1];
		I2 = Indices[i + 2];

		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &VertexList[I0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &VertexList[I1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &VertexList[I2].Color, sizeof(V3.Color));

		V1.X = FloatToFxd(VertexList[I0].X);
		V2.X = FloatToFxd(VertexList[I1].X);
		V3.X = FloatToFxd(VertexList[I2].X);

		V1.Y = FloatToFxd(VertexList[I0].Y);
		V2.Y = FloatToFxd(VertexList[I1].Y);
		V3.Y = FloatToFxd(VertexList[I2].Y);
		fxd_RasterizeTriAVX(Buffer,
			V1.X, V1.Y, V1.ColorArr,
			V2.X, V2.Y, V2.ColorArr,
			V3.X, V3.Y, V3.ColorArr);
	}
}
internal void DrawIndexedTriangleListAVX(IScreenBuffer *Buffer, Vertex *VertexList, int VertexCount, int *Indices, int IndexCount, void* mem){
	for(int i = 0; i < (IndexCount & ~2); i += 3){
		int I0, I1, I2;
		I0 = Indices[i + 0];
		I1 = Indices[i + 1];
		I2 = Indices[i + 2];

		struct fxd_Vertex V1, V2, V3;
		memcpy(&V1.Color, &VertexList[I0].Color, sizeof(V1.Color));
		memcpy(&V2.Color, &VertexList[I1].Color, sizeof(V2.Color));
		memcpy(&V3.Color, &VertexList[I2].Color, sizeof(V3.Color));

		V1.X = FloatToFxd(VertexList[I0].X);
		V2.X = FloatToFxd(VertexList[I1].X);
		V3.X = FloatToFxd(VertexList[I2].X);

		V1.Y = FloatToFxd(VertexList[I0].Y);
		V2.Y = FloatToFxd(VertexList[I1].Y);
		V3.Y = FloatToFxd(VertexList[I2].Y);
		RasterizerOutputAVX ResBuffer;
		ResBuffer.Data = (RasterizerOutputElementAVX*)mem;
		ResBuffer.ElementCount = Buffer->Width * Buffer->Height;


		fxd_RasterizeTriAVX2(Buffer,
			V1.X, V1.Y,
			V2.X, V2.Y,
			V3.X, V3.Y,
			&ResBuffer);


		RasterizerOutputElementAVX *El = ResBuffer.Data;
		
	}
}

internal Vertex PerspectiveDivide(Vertex v){
	Vertex Res = v;
	Res.X =  v.X / v.W;
	Res.Y =  v.Y / v.W;
	Res.Z =  v.Z / v.W;
	Res.W = 1.0f / v.W;
	return Res;
}

internal Vertex ViewportScale(struct viewport Viewport, Vertex v){
	Vertex Res = v;
	Res.X = (v.X + 1) * Viewport.Width * 0.5f + Viewport.TopLeftX;
	Res.Y = (1 - v.Y) * Viewport.Height * 0.5f + Viewport.TopLeftY;
	Res.Z = Viewport.MinDepth + v.Z * (Viewport.MaxDepth - Viewport.MinDepth);
	return Res;
}


internal void ScaleVertexList(struct Vertex *Vertices, int VertexCount, float ScaleX, float ScaleY, float ScaleZ){
	for(int i = 0; i < VertexCount; i++){
		Vertices[i].X *= ScaleX;
		Vertices[i].Y *= ScaleY;
		Vertices[i].Z *= ScaleZ;
	}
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
	static float delta = 1.0f;
	if(Input->KeyDown){
		delta -= 0.1f;
	}
	if(Input->KeyUp){
		delta += 0.1f;
	}
	unsigned BackgroundColor = 0xffa0a0a0;
	SetBackgroundColorAVX(Buffer, BackgroundColor);
	
	
	struct Vertex Vertices[] = {
		-0.5f,  0.5f, 1.0f, delta, {255.0f,    0.0f,   0.0f, 255.f},
		-0.5f, -0.5f, 1.0f, delta, {255.0f,    0.0f,   0.0f, 255.f},
		 0.5f,  0.5f, 1.0f, delta, {255.0f,    0.0f,   0.0f, 255.f},
		 0.5f, -0.5f, 1.0f, delta, {   0.0f, 255.0f,   0.0f, 255.f},
		
	};

	int Indices[] = {
		0,1,2,
		1,3,2

	};



	viewport Viewport;
	Viewport.TopLeftX = (float)-(Buffer->Width  / 2);
	Viewport.TopLeftY = (float)-(Buffer->Height / 2);
	Viewport.Width  = (float)Buffer->Width;
	Viewport.Height = (float)Buffer->Height;
	Viewport.MinDepth = 0.0f;
	Viewport.MaxDepth = 1.0f;


	for(int i = 0; i < ArrayCount(Vertices); i++){
		Vertex v = Vertices[i];
		v = PerspectiveDivide(v);
		v = ViewportScale(Viewport, v);
		Vertices[i] = v;

	}

	

	DrawIndexedTriangleList(Buffer, Vertices, ArrayCount(Vertices), Indices, ArrayCount(Indices),Viewport);
	
	
}


