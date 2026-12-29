/*
 * fVDI Bconout(con) redirection
 *
 * Copyright 1993, Johan Klockars, 2005 Standa Opichal
 * This software is licensed under the GNU General Public License.
 * Please, see LICENSE.TXT for further information.
 */

#include "fvdi.h"
#include "relocate.h"
#include "utility.h"
#include "function.h"


/* Returns 0 if the character has to be printed by the original Bconout() */
long CDECL bconout_char(long ch)
{
    static short esc = 0;
    static short inverse = 0;
    static short params = 0;
    static char str[] = " ";

    /* kputs() would call Bconout() again */
    if (kputs_to_console())
        return 0;

    ch &= 0xff;

    if (esc)
    {
        switch ((int) ch)
        {
        case 'p':
            inverse = 1;
            break;
        case 'q':
            inverse = 0;
            break;
        case 'K':
            ; /* fallthrough: delete to end of line (I guess) */
        case 'Y':
            params = 2;
            break;
        }

        esc = 0;
        return 1;
    }

    if (params > 0)
    {
        params--;
        return 1;
    }

    switch ((int) ch)
    {
    default:
        *str = (ch == 32 && inverse) ? '_' : ch;
        kputs(str);
        break;
    }

    return 1;
}
