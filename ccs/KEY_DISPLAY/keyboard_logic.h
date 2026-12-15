#ifndef KEYBOARD_LOGIC_H
#define KEYBOARD_LOGIC_H
/* Mask bit(row*3+column)=SW1..SW9. Shared with host verification. */
static Uint16 MatrixHasGhost(Uint16 mask)
{
    Uint16 a,b,shared;
    for(a=0;a<3;a++)for(b=a+1;b<3;b++) {
        shared=((mask>>(a*3))&(mask>>(b*3)))&7;
        if(shared && (shared&(shared-1)))return 1;
    }
    return 0;
}
static Uint16 KeepThreeNotes(Uint16 previous,Uint16 held)
{
    Uint16 result=previous&held&127U,d,count=0;
    for(d=0;d<7;d++)if(result&(1U<<d))count++;
    for(d=0;d<7 && count<3;d++)
        if((held&(1U<<d)) && !(result&(1U<<d))) {
            result|=1U<<d;count++;
        }
    return result;
}
#endif
