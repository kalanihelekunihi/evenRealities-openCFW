/* Stock source: D:\01_workspace\s200_ap510b_iar_git\third_party\cordio\ble-host\sources\stack\att\atts_ccc.c
 * (path string ROM 0x6dc8d4). G2 variant of the Cordio ATT server CCC module; native range 0x52bb64..0x52c66a.
 *
 * Upstream reference: third-party/local-vendor/sources/AmbiqSuite_R3.2.0/third_party/cordio/ble-host/
 * sources/stack/att/atts_ccc.c (Copyright (c) 2011-2018 Arm Ltd., (c) 2019 Packetcraft, Inc., Apache-2.0).
 * Product differences, all read from the stock disassembly:
 *   - attsCccAllocTbl 0x52bb8a, attsCccGetTbl 0x52bcea and attsCccFreeTbl 0x52be34 replace
 *     WSF_ASSERT((connId > 0) && (connId <= DM_CONN_MAX)) with a connId == 0 check that logs
 *     ATT WARN "Invalid connId in <fn>: %d" (lines 103/133/154) and returns NULL / nothing;
 *     there is no upper-bound check in these three;
 *   - AttsCccClearTable 0x52c3d0 ignores connId 0 or > DM_CONN_MAX (cmp #4, blt) with ATT WARN
 *     "AttsCccClearTable: Invalid connId=%d, ignoring" (line 397) before freeing;
 *   - other WSF_ASSERTs are compiled out; AM_VOS_SDK is not defined (attsCccWriteValue 0x52bff0 has
 *     only the prevValue != value test).
 * Trace sites use the product cascade (wsf_trace_g2.h); #line pins each site to the stock __LINE__
 * (AllocTbl 103, GetTbl 133, FreeTbl 154, MainCback 300, InitTable 352, ClearTable 392/397).
 * attsCccCb is stock RAM 0x20073b00 (literal 0x52c674): pCccTbl[3] +0, pSet +12, cback +16, setLen +20;
 * AttsCccRegister 0x52c224 stores attsCccMainCback into attsCb (0x2006e5f0) +0x26c. */
#include <string.h>
#include "wsf_types.h"
#include "wsf_assert.h"
#include "wsf_trace.h"
#include "wsf_buf.h"
#include "util/bstream.h"
#include "dm_api.h"
#include "att_api.h"
#include "att_main.h"
#include "atts_main.h"

/* Control block */
typedef struct
{
  uint16_t        *pCccTbl[DM_CONN_MAX];  /* Pointer to descriptor value tables */
  attsCccSet_t    *pSet;                  /* Array of CCC descriptor settings */
  attsCccCback_t  cback;                  /* Client callback function */
  uint8_t         setLen;                 /* Length of settings array */
} AttsCccCb_t;

/* Control block (stock 0x20073b00).  OPENCFW_ATTS_CCC_CB_EXTERN lets a test harness bind it to stock RAM. */
#ifdef OPENCFW_ATTS_CCC_CB_EXTERN
extern AttsCccCb_t attsCccCb;
#else
static AttsCccCb_t attsCccCb;
#endif

/* 0x52bb64 */
static void attsCccCback(dmConnId_t connId, uint8_t idx, uint16_t handle, uint16_t value)
{
  attsCccEvt_t  evt;

  evt.hdr.event = ATTS_CCC_STATE_IND;
  evt.hdr.param = connId;
  evt.idx = idx;
  evt.handle = handle;
  evt.value = value;

  (*attsCccCb.cback)(&evt);
}

/* 0x52bb8a */
static uint16_t *attsCccAllocTbl(dmConnId_t connId)
{
  if (connId == 0)
  {
#line 103
    ATT_TRACE_WARN1("Invalid connId in attsCccAllocTbl: %d", connId);
    return NULL;
  }

  /* if not already allocated */
  if (attsCccCb.pCccTbl[connId - 1] == NULL)
  {
    WSF_ASSERT(attsCccCb.setLen > 0);

    /* allocate new buffer */
    attsCccCb.pCccTbl[connId - 1] = WsfBufAlloc(attsCccCb.setLen * sizeof(uint16_t));
  }

  return attsCccCb.pCccTbl[connId - 1];
}

/* 0x52bcea */
static uint16_t *attsCccGetTbl(dmConnId_t connId)
{
  if (connId == 0)
  {
#line 133
    ATT_TRACE_WARN1("Invalid connId in attsCccGetTbl: %d", connId);
    return NULL;
  }

  return attsCccCb.pCccTbl[connId - 1];
}

/* 0x52be34 */
static void attsCccFreeTbl(dmConnId_t connId)
{
  if (connId == 0)
  {
#line 154
    ATT_TRACE_WARN1("Invalid connId in attsCccFreeTbl: %d", connId);
    return;
  }

  if (attsCccCb.pCccTbl[connId - 1] != NULL)
  {
    WsfBufFree(attsCccCb.pCccTbl[connId - 1]);
    attsCccCb.pCccTbl[connId - 1] = NULL;
  }
}

/* 0x52bf8e */
static uint8_t attsCccReadValue(dmConnId_t connId, uint16_t handle, uint8_t *pValue)
{
  attsCccSet_t  *pSet;
  uint16_t      *pTbl;
  uint8_t       i;

  /* find handle in handle array */
  for (pSet = attsCccCb.pSet, i = 0; i < attsCccCb.setLen; i++, pSet++)
  {
    if (pSet->handle == handle)
    {
      break;
    }
  }

  /* if handle not found return error */
  if (i == attsCccCb.setLen)
  {
    return ATT_ERR_NOT_FOUND;
  }

  /* get pointer to the table for this connection */
  if ((pTbl = attsCccGetTbl(connId)) != NULL)
  {
    /* read value */
    UINT16_TO_BSTREAM(pValue, pTbl[i]);

    return ATT_SUCCESS;
  }
  else
  {
    return ATT_ERR_RESOURCES;
  }
}

/* 0x52bff0 */
static uint8_t attsCccWriteValue(dmConnId_t connId, uint16_t handle, uint8_t *pValue)
{
  attsCccSet_t  *pSet;
  uint16_t      *pTbl;
  uint8_t       i;
  uint16_t      value;
  uint16_t      prevValue;

  /* find handle in handle array */
  for (pSet = attsCccCb.pSet, i = 0; i < attsCccCb.setLen; i++, pSet++)
  {
    if (pSet->handle == handle)
    {
      break;
    }
  }

  /* if handle not found return error */
  if (i == attsCccCb.setLen)
  {
    return ATT_ERR_NOT_FOUND;
  }

  BYTES_TO_UINT16(value, pValue);

  /* verify value range */
  if (((value != 0) && (value != ATT_CLIENT_CFG_NOTIFY) && (value != ATT_CLIENT_CFG_INDICATE)) ||
      ((value != 0) && ((value & pSet->valueRange) == 0)))
  {
    return ATT_ERR_VALUE_RANGE;
  }

  /* get pointer to the table for this connection */
  if ((pTbl = attsCccGetTbl(connId)) != NULL)
  {
    /* write value */
    prevValue = pTbl[i];
    pTbl[i] = value;

    /* if value changed call callback */
    if (prevValue != value)
    {
      attsCccCback(connId, i, handle, value);
    }

    return ATT_SUCCESS;
  }
  else
  {
    return ATT_ERR_RESOURCES;
  }
}

/* 0x52c0ac */
static uint8_t attsCccMainCback(dmConnId_t connId, uint8_t method, uint16_t handle, uint8_t *pValue)
{
#line 300
  ATT_TRACE_INFO2("attsCccMainCback connId=%d handle=%d", connId, handle);

  if (method == ATT_METHOD_READ)
  {
    return attsCccReadValue(connId, handle, pValue);
  }
  else
  {
    return attsCccWriteValue(connId, handle, pValue);
  }
}

/* 0x52c224 */
void AttsCccRegister(uint8_t setLen, attsCccSet_t *pSet, attsCccCback_t cback)
{
  attsCccCb.setLen = setLen;
  attsCccCb.pSet = pSet;
  attsCccCb.cback = cback;

  attsCb.cccCback = attsCccMainCback;
}

/* 0x52c244 */
void AttsCccInitTable(dmConnId_t connId, uint16_t *pCccTbl)
{
  uint8_t   i;
  uint16_t  *pTbl;

#line 352
  ATT_TRACE_INFO1("AttsCccInitTable connId=%d", connId);

  if ((pTbl = attsCccAllocTbl(connId)) != NULL)
  {
    /* if initializer table is passed in */
    if (pCccTbl != NULL)
    {
      /* initialize table */
      for (i = 0; i < attsCccCb.setLen; i++, pCccTbl++, pTbl++)
      {
        /* copy value */
        *pTbl = *pCccTbl;

        /* execute callback for each nonzero entry in table */
        if (*pCccTbl != 0)
        {
          attsCccCback(connId, i, ATT_HANDLE_NONE, *pCccTbl);
        }
      }
    }
    else
    {
      /* initialize table to zero */
      memset(pTbl, 0, (sizeof(uint16_t) * attsCccCb.setLen));
    }
  }
}

/* 0x52c3d0 */
void AttsCccClearTable(dmConnId_t connId)
{
#line 392
  ATT_TRACE_INFO1("AttsCccClearTable connId=%d", connId);

  if ((connId == 0) || (connId > DM_CONN_MAX))
  {
#line 397
    ATT_TRACE_WARN1("AttsCccClearTable: Invalid connId=%d, ignoring", connId);
    return;
  }

  attsCccFreeTbl(connId);
}

/* 0x52c5f2 */
uint16_t AttsCccGet(dmConnId_t connId, uint8_t idx)
{
  uint16_t      *pTbl;

  WSF_ASSERT(idx < attsCccCb.setLen);

  if ((pTbl = attsCccGetTbl(connId)) != NULL)
  {
    /* return value from table */
    return pTbl[idx];
  }
  else
  {
    return 0;
  }
}

/* 0x52c60e */
void AttsCccSet(dmConnId_t connId, uint8_t idx, uint16_t value)
{
  uint16_t      *pTbl;

  WSF_ASSERT(idx < attsCccCb.setLen);

  if ((pTbl = attsCccGetTbl(connId)) != NULL)
  {
    pTbl[idx] = value;
  }
}

/* 0x52c628 */
uint16_t AttsCccEnabled(dmConnId_t connId, uint8_t idx)
{
  WSF_ASSERT(idx < attsCccCb.setLen);

  /* check security level */
  if (DmConnSecLevel(connId) < attsCccCb.pSet[idx].secLevel)
  {
    return 0;
  }

  /* get value */
  return AttsCccGet(connId, idx);
}

/* 0x52c664 */
uint8_t AttsGetCccTableLen(void)
{
  return attsCccCb.setLen;
}
