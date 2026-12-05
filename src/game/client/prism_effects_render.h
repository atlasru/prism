#ifndef GAME_CLIENT_PRISM_EFFECTS_RENDER_H
#define GAME_CLIENT_PRISM_EFFECTS_RENDER_H

#include <base/color.h>
#include <base/math.h>
#include <engine/graphics.h>
#include <algorithm>
#include <cmath>

namespace PrismEffects
{
// Shared immediate-mode native primitives for the world and inspector preview.
// QuadParticle and QuadSegment must be called inside an untextured QuadsBegin/End.
inline void QuadSegment(IGraphics *pGraphics, vec2 From, vec2 To, float Width, ColorRGBA Color)
{
	const vec2 Delta = To - From;
	const float Length = length(Delta);
	if(Length < 0.001f || Width <= 0 || Color.a <= 0)
		return;
	const vec2 Normal = vec2(-Delta.y, Delta.x) * (Width * 0.5f / Length);
	pGraphics->SetColor(Color);
	IGraphics::CFreeformItem Item(From - Normal, From + Normal, To - Normal, To + Normal);
	pGraphics->QuadsDrawFreeform(&Item, 1);
}

// The endpoints always coincide with the actual interpolated hook. The shape
// is sampled from cosmetic time, not gameplay RNG or the frame counter.
inline void DrawElectricHook(IGraphics *pGraphics, vec2 From, vec2 To, float Time, int Owner, float Intensity, int Quality, ColorRGBA Color)
{
	const vec2 Delta = To - From;
	const float Length = length(Delta);
	if(Length < 0.001f || Color.a <= 0)
		return;
	Intensity = std::clamp(Intensity, 0.0f, 1.0f);
	const vec2 Normal = vec2(-Delta.y, Delta.x) / Length;
	const int Count = std::clamp(static_cast<int>(Length / 18.0f), 2, Quality <= 0 ? 16 : Quality == 1 ? 28 : 40);
	const float Phase = Time * 23.0f + Owner * 1.73f;
	auto Point = [&](int I) {
		if(I == 0)
			return From;
		if(I == Count)
			return To;
		const float T = static_cast<float>(I) / Count;
		const float Envelope = std::sin(T * pi);
		const float Wave = 0.7f * std::sin(I * 2.43f + Phase) + 0.3f * std::sin(I * 5.17f - Phase * 0.73f);
		return mix(From, To, T) + Normal * (Envelope * Wave * Intensity * std::min(9.0f, Length * 0.12f));
	};
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->QuadsSetRotation(0);
	for(int I = 0; I < Count; ++I)
	{
		const vec2 A = Point(I), B = Point(I + 1);
		if(Quality > 0 && Intensity > 0)
			QuadSegment(pGraphics, A, B, 5.0f + 4.0f * Intensity, Color.WithAlpha(Color.a * 0.13f * Intensity));
		QuadSegment(pGraphics, A, B, 1.8f, Color);
		QuadSegment(pGraphics, A, B, 0.7f, ColorRGBA(0.88f, 0.98f, 1.0f, Color.a * 0.8f));
	}
	pGraphics->QuadsEnd();
	pGraphics->SetColor(1, 1, 1, 1);
}

inline void DrawElectricImpact(IGraphics *pGraphics, vec2 Center, float Age, int Quality, ColorRGBA Color)
{
	constexpr float Duration = 0.38f;
	if(Age < 0 || Age >= Duration || Color.a <= 0)
		return;
	const float T = Age / Duration;
	const float Radius = 5.0f + 29.0f * (1.0f - (1.0f - T) * (1.0f - T));
	const float Fade = (1.0f - T) * (1.0f - T);
	const int Count = Quality <= 0 ? 12 : Quality == 1 ? 20 : 32;
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->QuadsSetRotation(0);
	for(int I = 0; I < Count; ++I)
	{
		const vec2 A = Center + direction(I * 2 * pi / Count) * Radius;
		const vec2 B = Center + direction((I + 1) * 2 * pi / Count) * Radius;
		if(Quality > 0)
			QuadSegment(pGraphics, A, B, 5.0f, Color.WithAlpha(Color.a * Fade * 0.12f));
		QuadSegment(pGraphics, A, B, 1.7f, Color.WithAlpha(Color.a * Fade * 0.8f));
	}
	pGraphics->QuadsEnd();
	pGraphics->SetColor(1, 1, 1, 1);
}

inline void QuadParticle(IGraphics *pGraphics, vec2 Center, int Mode, float Size, float Phase, ColorRGBA Color)
{
	pGraphics->SetColor(Color);
	if(Mode == 2)
	{
		// Four-point sparkle, made from two thin diamonds.
		const vec2 X = direction(Phase) * Size;
		const vec2 Y(-X.y, X.x);
		IGraphics::CFreeformItem aQuads[] = {
			{Center - X, Center - Y * 0.22f, Center + Y * 0.22f, Center + X},
			{Center - Y, Center - X * 0.22f, Center + X * 0.22f, Center + Y}};
		pGraphics->QuadsDrawFreeform(aQuads, 2);
		return;
	}
	if(Mode == 3)
	{
		// Original heart silhouette: bounded 16-triangle fan.
		auto Point = [&](float T) {
			const float S = std::sin(T);
			return Center + vec2(S * S * S, -(13 * std::cos(T) - 5 * std::cos(2 * T) - 2 * std::cos(3 * T) - std::cos(4 * T)) / 16.0f) * Size;
		};
		for(int i = 0; i < 16; ++i)
		{
			IGraphics::CFreeformItem Item(Center, Point(i * 2 * pi / 16), Center, Point((i + 1) * 2 * pi / 16));
			pGraphics->QuadsDrawFreeform(&Item, 1);
		}
		return;
	}
	const vec2 X = direction(Phase) * Size;
	const vec2 Y(-X.y * 0.45f, X.x * 0.45f);
	IGraphics::CFreeformItem Item(Center - X, Center - Y, Center + Y, Center + X);
	pGraphics->QuadsDrawFreeform(&Item, 1);
	QuadSegment(pGraphics, Center - X * 0.7f, Center + X * 0.7f, std::max(0.4f, Size * 0.08f), ColorRGBA(Color.r * 0.55f, Color.g * 0.55f, Color.b * 0.55f, Color.a));
}

inline void DrawParticle(IGraphics *pGraphics, vec2 Center, int Mode, float Size, float Phase, ColorRGBA Color, bool Glow)
{
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->QuadsSetRotation(0);
	if(Glow)
		QuadParticle(pGraphics, Center, Mode, Size * 1.6f, Phase, Color.WithAlpha(Color.a * 0.12f));
	QuadParticle(pGraphics, Center, Mode, Size, Phase, Color);
	pGraphics->QuadsEnd();
	pGraphics->SetColor(1, 1, 1, 1);
}

inline void DrawHighlight(IGraphics *pGraphics, vec2 Center, float Scale, float Width, float Rounding, ColorRGBA Color, float FillAlpha, float OutlineAlpha)
{
	const float W = 48 * Scale, H = 56 * Scale;
	const float X = Center.x - W / 2, Y = Center.y - H / 2;
	const float Radius = std::clamp(Rounding, Width, std::min(W, H) * 0.5f);
	pGraphics->TextureClear();
	pGraphics->DrawRect(X, Y, W, H, Color.WithAlpha(Color.a * FillAlpha), IGraphics::CORNER_ALL, Radius);
	pGraphics->QuadsBegin();
	pGraphics->QuadsSetRotation(0);
	const ColorRGBA Outline = Color.WithAlpha(Color.a * OutlineAlpha);
	QuadSegment(pGraphics, vec2(X + Radius, Y + Width / 2), vec2(X + W - Radius, Y + Width / 2), Width, Outline);
	QuadSegment(pGraphics, vec2(X + Radius, Y + H - Width / 2), vec2(X + W - Radius, Y + H - Width / 2), Width, Outline);
	QuadSegment(pGraphics, vec2(X + Width / 2, Y + Radius), vec2(X + Width / 2, Y + H - Radius), Width, Outline);
	QuadSegment(pGraphics, vec2(X + W - Width / 2, Y + Radius), vec2(X + W - Width / 2, Y + H - Radius), Width, Outline);
	const vec2 aCenters[] = {vec2(X + W - Radius, Y + H - Radius), vec2(X + Radius, Y + H - Radius), vec2(X + Radius, Y + Radius), vec2(X + W - Radius, Y + Radius)};
	pGraphics->SetColor(Outline);
	for(int Corner = 0; Corner < 4; ++Corner)
		for(int Step = 0; Step < 6; ++Step)
		{
			const vec2 A = direction((Corner + Step / 6.0f) * pi / 2);
			const vec2 B = direction((Corner + (Step + 1) / 6.0f) * pi / 2);
			IGraphics::CFreeformItem Item(aCenters[Corner] + A * Radius, aCenters[Corner] + A * (Radius - Width), aCenters[Corner] + B * Radius, aCenters[Corner] + B * (Radius - Width));
			pGraphics->QuadsDrawFreeform(&Item, 1);
		}
	pGraphics->QuadsEnd();
	pGraphics->SetColor(1, 1, 1, 1);
}
}
#endif
