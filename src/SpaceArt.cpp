#include "SpaceArt.h"
#include "TileMap.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace
{
SDL_Surface *sky = NULL;
SDL_Surface *mist = NULL;
int currentSky = -1;
SDL_Surface *lights[3] = {};

SDL_Surface *canvas(int w, int h, bool alpha = false)
{
	SDL_Surface *s = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32,
		0xff0000, 0xff00, 0xff, alpha ? 0xff000000 : 0);
	if(!s)
	{
		std::cerr << "SDL: " << SDL_GetError() << std::endl;
		exit(1);
	}
	SDL_FillRect(s, NULL, 0);
	return s;
}

SDL_Surface *optimize(SDL_Surface *s, bool alpha)
{
	if(!s || !SDLBase::getScreen())
		return s;
	SDL_Surface *converted = alpha ? SDL_DisplayFormatAlpha(s) : SDL_DisplayFormat(s);
	if(!converted)
		return s;
	SDL_FreeSurface(s);
	return converted;
}

void block(SDL_Surface *s, int x, int y, int w, int h, Uint32 color)
{
	SDL_Rect r = {};
	r.x = x; r.y = y; r.w = w; r.h = h;
	SDL_FillRect(s, &r, color | 0xff000000);
}

// Ruido de valor em varias escalas. O fundo e calculado uma vez, sem
// consumir numeros da sequencia usada para gerar o mapa.
float noise(int x, int y)
{
	unsigned n = x * 1597334677u + y * 3812015801u;
	n = (n ^ (n >> 16)) * 2246822519u;
	return ((n ^ (n >> 13)) & 65535) / 65535.f;
}

float clouds(float x, float y)
{
	int i = (int)floorf(x), j = (int)floorf(y);
	float a = x-i, b = y-j;
	a *= a * (3 - 2*a);
	b *= b * (3 - 2*b);
	return (noise(i,j)*(1-a) + noise(i+1,j)*a)*(1-b) +
	       (noise(i,j+1)*(1-a) + noise(i+1,j+1)*a)*b;
}

int rgb(int r, int g, int b)
{
	r = (std::max)(0, (std::min)(255, r));
	g = (std::max)(0, (std::min)(255, g));
	b = (std::max)(0, (std::min)(255, b));
	return (r << 16) | (g << 8) | b;
}

SDL_Surface *makeSky(int sector)
{
	SDL_Surface *s = canvas(WORLD_BUFFER_W + 210, WORLD_BUFFER_H + 210);
	for(int y = 0; y < s->h; y += 3)
		for(int x = 0; x < s->w; x += 3)
		{
			float u = x/185.f + sector*11, v = y/140.f;
			float dust = clouds(u, v) + .45f * clouds(3*u, 3*v)
			           + .22f * clouds(8*u, 8*v) + .10f * clouds(21*u, 21*v);
			float band = (y + 0.39f*x - 820)/165.f + 2.7f*(dust-.88f);
			float light = floorf(18 * dust*dust / (1 + band*band)) / 18;
			float blue = clouds(0.52f*u + 32, 0.7f*v);
			int color = rgb(5 + light*(67-58*blue), 10 + light*(12+46*blue), 29 + light*84);

			// Gigante gelado e aneis inclinados, com o lado noturno em sombra.
			float dx = x - (sector == 0 ? 880 : 500 + 93*sector), dy = y - 408;
			if(sector == 2 || sector == 3 || sector == 4) dx += 2000;
			float d = sqrtf(dx*dx + dy*dy);
			float lat = dy + dx*.31f;
			float ring = sqrtf(dx*dx + lat*lat*19);
			if(d < 162)
			{
				float z = sqrtf(162*162 - d*d);
				float sun = fmaxf(0, (-dx*.57f - dy*.81f - z*.19f) / 162);
				float stripe = clouds(4+dx*.008f, 20+(lat+z*.32f)*.085f);
				float intensity = floorf(sun * (7+5*stripe)) / 12;
				color = rgb(15 + 60*intensity, 22+78*intensity, 55+112*intensity);
				if(d > 157 && sun > 0.12f)
					color = sun > .55f ? 0x74AFCE : 0x566BA7;
			}
			if(ring > 198 && ring < 325 && (d >= 162 || lat > 0))
			{
				if(ring < 210 || (ring > 220 && ring < 285) || ring > 310)
					color = ring < 222 || ring > 310 ? 0x414778 :
					        (int(ring/7)%3 ? 0x61689A : 0x8086B2);
			}
			int r = (color>>16)&255, g = (color>>8)&255, b = color&255;
			switch(sector)
			{
				case 1: color = rgb(r, b*.73f, b*.87f); break;
				case 2: color = rgb(b*.91f, g*.92f, b*.52f); break;
				case 3: color = rgb(b*.78f, g*.62f, b*1.22f); break;
				case 4: color = rgb(r*.95f, g*.5f, b*.8f); break;
				case 5: color = rgb(b*.94f, r*.56f, b*.71f); break;
				case 6: color = rgb(g*.72f, b*.63f, b*1.22f); break;
			}
			block(s, x, y, 3, 3, color);
		}
	std::minstd_rand stars(417);
	for(int i = 0; i < 1850; ++i)
	{
		int x = stars()%s->w, y = stars()%s->h;
		int dx = x - (sector ? 500 + 93*sector : 880);
		if((sector < 2 || sector > 4) && dx*dx + (y-408)*(y-408) <= 163*163) continue;
		int size = i%8 ? 1 : 2;
		block(s, x, y, size, size, i%3 ? 0x49598A : 0x819DC5);
	}
	return optimize(s, false);
}

void station(int x, int y, bool wreck)
{
	// Silhueta em segundo plano. Na carcaca, faltam parte da trelica e
	// uma das asas solares. Os fragmentos seguem a mesma paralaxe.
	auto rect = [=](int i, int j, int w, int h, int color) {
		SDLBase::drawRect(x+i, y+j, w, h, color);
	};
	const int hull = 0x182747, edge = 0x364568, shadow = 0x0C1530;
	rect(-88,-5,176,10,shadow);
	rect(-88,-5,176,3,edge);
	for(int sign : {-1,1})
	{
		if(wreck && sign == 1) continue;
		for(int i = 0; i < 5; ++i)
		{
			int a = sign*(46 + 15*i)-6;
			rect(a,-30,13,60,shadow);
			for(int j = 0; j < 7; ++j)
				rect(a+2,-28+8*j,9,6, j%3 ? hull : 0x293963);
			rect(a,-30,13,2,edge);
		}
	}
	rect(-11,-59,22,107,shadow);
	rect(-7,-57,6,94,hull);
	rect(-3,-86,3,29,edge);
	rect(-21,-30,42,56,shadow);
	rect(-18,-29,36,37,hull);
	rect(-26,-14,52,6,edge);
	rect(-17,-33,34,5,edge);
	for(int i = 0; i < 4; ++i)
		rect(-14+8*i,-22,4,3,0x58899F);
	if(wreck)
		for(int i = 0; i < 13; ++i)
			rect(63 + (i*43)%89, (i*29)%76-30, 4+i%11, 5+i%5, i%2 ? hull : edge);
}
}

void SpaceArt::background(float cameraX, float cameraY, int sector)
{
	if(!sky || currentSky != sector)
	{
		if(sky) SDL_FreeSurface(sky);
		sky = makeSky(sector);
		currentSky = sector;
	}
	SDL_Rect dst = {};
	dst.x = -20 - cameraX*.12f;
	dst.y = -20 - cameraY*.12f;
	SDLBase::renderSurface(sky, NULL, &dst);
	for(int i = 0; i < 230; ++i)
	{
		float depth = i%2 ? .29f : .49f;
		int x = (int)(noise(i,2)*2000 - depth*cameraX);
		int y = (int)(noise(i,8)*1600 - depth*cameraY);
		if(i%9 == 0)
		{
			SDLBase::drawRect(x-4,y,10,2,0x5376AD);
			SDLBase::drawRect(x,y-4,2,10,0x5376AD);
		}
		SDLBase::drawRect(x,y,2,2,i%3 ? 0x8C9CC7 : 0xE1F9FF);
	}
	if(sector == 2)
	{
		for(int i = 0; i < 80; ++i)
		{
			int x = (int)(noise(i,23)*2100 - cameraX*.45f);
			int y = (int)(1200 - x*.52f - cameraY*.45f + noise(i,42)*310 - 200);
			int size = 5 + i%12;
			SDLBase::drawRect(x-size,y-size,2*size,size*2,0x342134);
			SDLBase::drawRect(x-size-3,y-size+4,2*size+6,size,0x513041);
			SDLBase::drawRect(x-size,y-size,size,4,0x875549);
		}
	}
	else if(sector == 5)
	{
		for(int i = 0; i < 7; ++i)
		{
			int x = 135 + i*310 - cameraX*.48f, y = 500 + (i%3)*180 - cameraY*.48f;
			station(x,y,false);
			SDLBase::drawRect(x-8,y-94,13,10,0xDE7199);
		}
	}
	else if(sector < 2)
	{
		station(319 - cameraX*.37f, 548 - cameraY*.37f, false);
		station(1290 - cameraX*.55f, 998 - cameraY*.55f, true);
		if(sector == 1) station(930-cameraX*.42f,775-cameraY*.42f,true);
	}
}

// Mascara centrada na nave. As setas e os textos sao desenhados depois.
void SpaceArt::fog(int x, int y)
{
	if(!mist)
	{
		mist = canvas(WORLD_BUFFER_W*2, WORLD_BUFFER_H*2, true);
		for(int j = 0; j < mist->h; j += 8)
			for(int i = 0; i < mist->w; i += 8)
			{
				float d = hypotf(i-WORLD_BUFFER_W, j-WORLD_BUFFER_H);
				Uint32 alpha = fminf(168, fmaxf(0, (d-175)*.55f));
				SDL_Rect r = {};
				r.x = i; r.y = j; r.w = r.h = 8;
				SDL_FillRect(mist, &r, (alpha<<24)|0x301650);
			}
		mist = optimize(mist, true);
	}
	SDL_Rect dst = {};
	dst.x = x-WORLD_BUFFER_W; dst.y = y-WORLD_BUFFER_H;
	SDLBase::renderSurface(mist,NULL,&dst);
}

void SpaceArt::glow(int x, int y, Light light)
{
	if(!lights[light])
	{
		static const Uint32 hues[] = {0x0CD9FF, 0xFF8748, 0xAD64FF};
		SDL_Surface *s = lights[light] = canvas(72, 72, true);
		for(int j = 0; j < 72; j += 2)
			for(int i = 0; i < 72; i += 2)
			{
				float d = hypotf(i-35, j-35)/36;
				if(d >= 1) continue;
				SDL_Rect r = {};
				r.x = i; r.y = j; r.w = r.h = 2;
				Uint32 alpha = (Uint32)(160*(1-d)*(1-d));
				SDL_FillRect(s, &r, hues[light] | (alpha<<24));
			}
		lights[light] = optimize(s, true);
	}
	SDL_Rect dst = {};
	dst.x = x-36; dst.y = y-36;
	SDLBase::renderSurface(lights[light], NULL, &dst);
}

void SpaceArt::journeyPath(int sector, int y)
{
	int first = SCREEN_W/2 - 180;
	for(int i = 1; i <= 6; ++i)
	{
		int x = first+(i-1)*72;
		int color = i == sector ? 0xFFCD72 : i < sector ? 0x62F7DD : 0x547497;
		if(i > 1) SDLBase::drawRect(x-60,y-1,48,2,i <= sector ? 0x45BBB4 : 0x304665);
		if(i == sector)
		{
			glow(x,y,AMBER);
			SDLBase::drawCircle(x,y,12,color);
		}
		if(i == 6)
		{
			SDLBase::drawCircle(x,y,8,color);
			SDLBase::drawRect(x-4,y-4,5,4,color);
			SDLBase::drawRect(x,y,4,5,color);
		}
		else
		{
			SDLBase::drawRect(x-5,y-5,10,10,color);
			if(i > sector) SDLBase::drawRect(x-3,y-3,6,6,0x081326);
		}
	}
}

void SpaceArt::arrival(float x, float y, int elapsed)
{
	if(elapsed >= 680) return;
	float t = elapsed/680.f;
	for(int i = 0; i < 58; ++i)
	{
		float a = 6.283185f*noise(i,29);
		float dx = cosf(a), dy = sinf(a);
		float r = 82+noise(i,30)*420+t*570;
		float end = r+(1-t)*(45+noise(i,31)*115);
		SDLBase::drawLine(x+dx*r,y+dy*r,x+dx*end,y+dy*end,i%3 ? 0x477BA6 : 0x82EBFE,2);
	}
}

void SpaceArt::release()
{
	for(auto &light : lights)
	{
		if(light) SDL_FreeSurface(light);
		light = NULL;
	}
	if(sky) SDL_FreeSurface(sky);
	sky = NULL;
	if(mist) SDL_FreeSurface(mist);
	mist = NULL;
}

// Meia fuselagem, do eixo central para a ponta da asa. Cada pixel ocupa
// 4 x 4 unidades. O centro e o tamanho coincidem com a caixa da nave.
SDL_Surface *SpaceArt::ship(int hull, int paint)
{
	static const char *hyperion[] = {
		"k", "wK", "wK", "wsK", "wsK", "wbK", "bcsk", "cfgk",
		"cggk", "bgsk", "bssk  k", "wskk  sk", "wsskk wk", "wwsbkkwk",
		"wwsbgkwsK", "wssbgkwssk", "wsskkbwoosk", "wsbbsswoosk",
		"sbkkwwwwssk", "bkgkssskbbsk", "kkckbbk  ksk", " kfk      kk",
		" kgk", " kk", ""
	};
	static const char *vesper[] = {
		"k","cK","wK","wK","wsk","wgk","cgk","cgsk","bgsk","bssk     k",
		"wbsk     ck","wwbk    wbk","wsbsk   wsk","bsbsk  wbsk","wbbgsk wgsk",
		"wswwsgkwgsk","bsswwswwgsk","kbbsswwoobk"," cgkbssbbk"," cfk  bsk",
		" cgk  bsk","  k   bk","      ck","      k",""
	};
	static const char *atlas[] = {
		"kkk","wwsk","wssk   kk","ssbbk  wok","bggbk  wsk","gccgbkkwwsk",
		"cccgbswwsbk","gggbsswssbk","bbbsbbwsbbk","wwwssbgssbk","wwsssbgsobk",
		"bbbsbbgsobk","wswwbsgssbk","wswwbswssbk","ssbbsswbssk","bbggbbswwbk",
		"wswwssbbbsk","ssbbssgggsk","bkggkbbbbbk","kkcckk  ck"," kgck   fk",
		" kbbk   ck","  kk    k","", ""
	};
	const char *const *rows = hull == 1 ? vesper : hull == 2 ? atlas : hyperion;
	SDL_Surface *s = canvas(94,100,true);
	for(int i = 0; i < 25; ++i)
		for(int j = 0; rows[i][j]; ++j)
		{
			int color;
			switch(rows[i][j])
			{
				case ' ': continue;
				case 'w': color = 0xF1FBFF; break;
				case 's': color = 0xA8C6E4; break;
				case 'b': color = 0x466596; break;
				case 'g': color = 0x009BCF; break;
				case 'c': color = 0x38F0FF; break;
				case 'f': color = 0xCEFFFF; break;
				case 'o': color = 0xFF8055; break;
				default: color = 0x0B1635;
			}
			if(paint)
			{
				if(rows[i][j] == 'w') color = paint == 1 ? 0xFFCE79 : 0x92FAD6;
				if(rows[i][j] == 's') color = paint == 1 ? 0xCD573B : 0x7B62CF;
				if(rows[i][j] == 'g') color = paint == 1 ? 0xFB823A : 0x42CCA0;
				if(rows[i][j] == 'c') color = paint == 1 ? 0xFFF780 : 0xFF85E8;
			}
			for(int sign : {-1,1})
				block(s,45+sign*4*j,4*i,4,4,color);
		}
	return optimize(s, true);
}

SDL_Surface *SpaceArt::panels()
{
	SDL_Surface *s = canvas(6*TILE_SIZE,6*TILE_SIZE,true);
	for(int tile = 0; tile < 36; ++tile)
	{
		auto rect = [=](int x,int y,int w,int h,int color) {
			block(s, tile%6*TILE_SIZE+x, tile/6*TILE_SIZE+y, w,h,color);
		};
		int face = tile%3 == 0 ? 0x223554 : (tile%3 == 1 ? 0x273956 : 0x2B3C59);
		int edge = 0x4E6686, inset = 0x111F38;
		rect(1,7,73,61,inset);
		rect(7,1,61,73,inset);
		rect(7,2,61,3,edge);
		rect(3,7,69,59,face);
		rect(7,5,61,64,face);
		rect(3,7,3,56,edge);
		rect(10,68,55,2,0x364967);
		for(int i : {9,62})
			for(int j : {9,62})
				rect(i,j,4,4,edge);
		switch(tile%6)
		{
			case 0:
			case 1:
				for(int k = 0; k < 5; ++k)
				{
					rect(16,17+k*9,43,6,inset);
					rect(16,17+k*9,43,2,0x39506F);
				}
				break;
			case 2:
				rect(8,26,59,22,inset);
				for(int k = 0; k < 5; ++k)
				{
					rect(13+k*10,30,6,14,0x235777);
					rect(13+k*10,30,6,4,0x56B9CC);
				}
				break;
			case 3:
				rect(12,46,51,11,inset);
				for(int i = 0; i < 4; ++i)
					for(int j = 0; j < 3; ++j)
						rect(14+i*12+j*2,53-j*3,6,3,0xBA8050);
				rect(12,17,51,3,edge);
				break;
			default:
				rect(17,16,41,43,inset);
				rect(19,18,37,39,edge);
				rect(19,21,37,36,face);
				rect(28,36,19,4,inset);
				if(tile%2) rect(28,36,10,3,0x539DB1);
		}
	}
	return optimize(s, true);
}
