/* Isolated FreeType 2.9.1 ttinterp.c function for the G2 hybrid image.
 * Compiling the whole truetype.c unit specializes IP to zero at its only
 * visible call site; this translation unit preserves the callable ABI.
 * The function body follows the pinned upstream implementation.
 */
#include <ft2build.h>
#include FT_INTERNAL_DEBUG_H
#include "ttinterp.h"

FT_LOCAL_DEF( void )
TT_Goto_CodeRange( TT_ExecContext exec, FT_Int range, FT_Long IP )
{
  TT_CodeRange* coderange;

  FT_ASSERT( range >= 1 && range <= 3 );
  coderange = &exec->codeRangeTable[range - 1];
  FT_ASSERT( coderange->base );
  FT_ASSERT( IP <= coderange->size );

  exec->code = coderange->base;
  exec->codeSize = coderange->size;
  exec->IP = IP;
  exec->curRange = range;
}
