#include <c64/memmap.h>
#include <c64/vic.h>
#include <gfx/bitmap.h>
#include <string.h>
#include <conio.h>
#include <stdio.h>
#include <gfx/vector3d.h>
#include <math.h>
#include <fixmath.h>

char * const Color = (char *)0xd000;
char * const Hires = (char *)0xe000;

Bitmap ScreenA;
Bitmap ScreenB;

Bitmap *front = &ScreenA;  // le buffer actuellement affiché
Bitmap *back  = &ScreenB;  // le buffer sur lequel on dessine

void init(void)
{
	mmap_trampoline();
	mmap_set(MMAP_RAM);

	memset(Color, 0x01, 1000);
	memset(Hires, 0x00, 8000);

	mmap_set(MMAP_NO_ROM);

	vic_setmode(VICM_HIRES, Color, Hires);

	vic.color_border = VCOL_WHITE;

	//bm_init(&Screen, Hires, 40, 25);
	bm_alloc(&ScreenA, 40, 25);
	bm_alloc(&ScreenB, 40, 25);

	bm_fill(&ScreenA, 0);
	bm_fill(&ScreenB, 0);
}

/*
void afficheEcran(bool effaceBmp)
{
    memcpy(Hires,Screen.data,Screen.cheight*Screen.cwidth*8);
    if (effaceBmp) bm_fill(&Screen, 0);
}
*/

void afficheEcranDouble(void)
{
    // Copier le buffer back dans la mémoire vidéo
    memcpy(Hires, back->data, back->cheight * back->cwidth * 8);

    // Effacer le back buffer pour le prochain frame
    bm_fill(back, 0);

    // Permuter front et back
    Bitmap *tmp = front;
    front = back;
    back = tmp;
}


void done(void)
{
	mmap_set(MMAP_ROM);

//	getch();

	vic_setmode(VICM_TEXT, (char *)0x0400, (char *)0x1000);
}

ClipRect	cr = {0, 0, 320, 200};


struct Point
{
	int x, y;	
};


__striped	Point	tcorners[8], pcorners[8];

void drawCube(void)
{
	for(char i=0; i<8; i++)
	{
		if (!(i & 1))
			bmu_line(back, tcorners[i].x, tcorners[i].y, tcorners[i | 1].x, tcorners[i | 1].y, 0xff, LINOP_OR);
		if (!(i & 2))
			bmu_line(back, tcorners[i].x, tcorners[i].y, tcorners[i | 2].x, tcorners[i | 2].y, 0xff, LINOP_OR);
		if (!(i & 4))
			bmu_line(back, tcorners[i].x, tcorners[i].y, tcorners[i | 4].x, tcorners[i | 4].y, 0xff, LINOP_OR);
		pcorners[i] = tcorners[i];
	}
}

F12Vector3	corners[8];

F12Matrix3	rmat, tmat;

int main(void)
{
	init();

	for(char i=0; i<8; i++)
	{
		corners[i].v[0] = (i & 1) ? -FIX12_ONE : FIX12_ONE;
		corners[i].v[1] = (i & 2) ? -FIX12_ONE : FIX12_ONE;
		corners[i].v[2] = (i & 4) ? -FIX12_ONE : FIX12_ONE;
	}
 	
	for(int k=0; k<100; k++)
	{
		f12mat3_set_rotate_x(&rmat, 0.1 * k);
		f12mat3_set_rotate_y(&tmat, 0.06 * k);
		f12mat3_mmul(&rmat, &tmat);

	 	for(char i=0; i<8; i++)
		{
			F12Vector3	vd;

			f12vec3_mmul(&vd, &rmat, corners + i);

			tcorners[i].x = lmuldiv16s(vd.v[0], 140, vd.v[2] + 4 * FIX12_ONE) + 160;
			tcorners[i].y = lmuldiv16s(vd.v[1], 140, vd.v[2] + 4 * FIX12_ONE) + 100;
		}

		drawCube();
		afficheEcranDouble();
	}

	done();

	return 0;
}