#include "spinwin_directdraw_create_surface.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
typedef struct Fake {
 uint32_t expected_this,expected_offset,expected_outer,hr,returned;
 const uint32_t *expected_out; size_t calls; int desc_ok,out_ok;
} Fake;
static uint32_t invoke(void *ctx,uint32_t self,uint32_t offset,
 void *descriptor,uint32_t *out,uint32_t outer)
{
 Fake *f=ctx; ++f->calls;
 SpinWinCreateSurfaceDesc *desc=(SpinWinCreateSurfaceDesc *)descriptor;
 f->desc_ok=desc->size==0x6cU&&desc->flags==0x0fU&&desc->width==20U&&desc->height==30U&&desc->caps==0x40U;
 f->out_ok=out==f->expected_out;
 if(f->hr==0U) desc->pitch=16;
 if(self!=f->expected_this||offset!=f->expected_offset||outer!=f->expected_outer) return UINT32_C(0x80004005);
 if(f->hr==0U) *out=f->returned;
 return f->hr;
}
static int test_pool_composition_and_exact_call(void)
{
 SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY]={{0}};
 Fake f={0};
 SpinWinDirectDrawCreateSurfaceBackend dd={UINT32_C(0x008ECBA0),invoke,&f};
 SpinWinSurfacePoolBackend pool={records,spinwin_directdraw_create_surface_adapter,&dd};
 SpinWinSurfacePoolCreateOutcome out;
 f.expected_this=UINT32_C(0x008ECBA0); f.expected_offset=SPINWIN_IDIRECTDRAW_CREATESURFACE_VTABLE_OFFSET;
 f.expected_outer=0U; f.expected_out=&records[0].guest_surface_interface; f.returned=UINT32_C(0x12345678);
 CHECK(spinwin_create_offscreen_surface(&pool,20U,30U,&out)==&records[0]);
 CHECK(out.status==SPINWIN_SURFACE_POOL_CREATE_OK&&out.hresult==0U&&out.slot_index==0U);
 CHECK(f.calls==1U&&f.desc_ok&&f.out_ok);
 CHECK(records[0].guest_surface_interface==UINT32_C(0x12345678)&&records[0].occupied_tag==UINT32_MAX);
 CHECK(records[0].reserved[0]==20U&&records[0].reserved[1]==30U);
 CHECK(out.desc.pitch==16);
 CHECK(records[0].reserved[2]==36U);
 return 0;
}
static int test_hresult_propagates_and_failed_slot_stays_free(void)
{
 SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY]={{0}};
 Fake f={0}; SpinWinDirectDrawCreateSurfaceBackend dd={UINT32_C(0x008ECBA0),invoke,&f};
 SpinWinSurfacePoolBackend pool={records,spinwin_directdraw_create_surface_adapter,&dd};
 SpinWinSurfacePoolCreateOutcome out;
 f.expected_this=UINT32_C(0x008ECBA0); f.expected_offset=SPINWIN_IDIRECTDRAW_CREATESURFACE_VTABLE_OFFSET;
 f.expected_outer=0U; f.expected_out=&records[0].guest_surface_interface; f.hr=UINT32_C(0x8876000F);
 CHECK(spinwin_create_offscreen_surface(&pool,20U,30U,&out)==NULL);
 CHECK(out.status==SPINWIN_SURFACE_POOL_CREATE_FAILED&&out.hresult==UINT32_C(0x8876000F));
 CHECK(f.calls==1U&&f.out_ok&&records[0].occupied_tag==0U&&records[0].guest_surface_interface==0U);
 return 0;
}
static int test_null_inputs_and_bad_descriptor_size_are_rejected(void)
{
 Fake f={0}; SpinWinDirectDrawCreateSurfaceBackend dd={UINT32_C(0x008ECBA0),invoke,&f};
 SpinWinCreateSurfaceDesc desc={0}; uint32_t out=UINT32_C(0xAABBCCDD); desc.size=sizeof(desc);
 CHECK(spinwin_directdraw_create_surface_adapter(NULL,&desc,&out)==SPINWIN_DDERR_INVALIDPARAMS);
 CHECK(spinwin_directdraw_create_surface_adapter(&dd,NULL,&out)==SPINWIN_DDERR_INVALIDPARAMS);
 CHECK(spinwin_directdraw_create_surface_adapter(&dd,&desc,NULL)==SPINWIN_DDERR_INVALIDPARAMS);
 desc.size=0U;
 CHECK(spinwin_directdraw_create_surface_adapter(&dd,&desc,&out)==SPINWIN_DDERR_INVALIDPARAMS);
 CHECK(f.calls==0U&&out==UINT32_C(0xAABBCCDD));
 return 0;
}
static int test_missing_this_or_invoke_is_rejected(void)
{
 SpinWinCreateSurfaceDesc desc={0}; uint32_t out=0U; Fake f={0};
 SpinWinDirectDrawCreateSurfaceBackend no_this={0U,invoke,&f};
 SpinWinDirectDrawCreateSurfaceBackend no_invoke={UINT32_C(0x008ECBA0),NULL,&f}; desc.size=sizeof(desc);
 CHECK(spinwin_directdraw_create_surface_adapter(&no_this,&desc,&out)==SPINWIN_DDERR_INVALIDPARAMS);
 CHECK(spinwin_directdraw_create_surface_adapter(&no_invoke,&desc,&out)==SPINWIN_DDERR_INVALIDPARAMS);
 CHECK(f.calls==0U); return 0;
}
static int test_full_pool_skips_backend_call(void)
{
 SpinWinSurfaceRecord records[SPINWIN_SURFACE_POOL_CAPACITY]={{0}};
 Fake f={0}; SpinWinDirectDrawCreateSurfaceBackend dd={UINT32_C(0x008ECBA0),invoke,&f};
 SpinWinSurfacePoolBackend pool={records,spinwin_directdraw_create_surface_adapter,&dd};
 SpinWinSurfacePoolCreateOutcome out;
 for(size_t i=0;i<SPINWIN_SURFACE_POOL_CAPACITY;i++) records[i].occupied_tag=UINT32_MAX;
 CHECK(spinwin_create_offscreen_surface(&pool,20U,30U,&out)==NULL);
 CHECK(out.status==SPINWIN_SURFACE_POOL_CREATE_FULL&&f.calls==0U); return 0;
}
int main(void)
{
 int fails=0;
 fails+=test_pool_composition_and_exact_call();
 fails+=test_hresult_propagates_and_failed_slot_stays_free();
 fails+=test_null_inputs_and_bad_descriptor_size_are_rejected();
 fails+=test_missing_this_or_invoke_is_rejected();
 fails+=test_full_pool_skips_backend_call();
 if(fails) return 1;
 puts("spinwin_directdraw_create_surface: 5 tests passed");
 return 0;
}
