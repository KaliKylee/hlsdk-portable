#ifndef PARTICLEMAN_H
#define PARTICLEMAN_H

#include "interface.h"
#include "pman_triangleffect.h"

#define PARTICLEMAN_INTERFACE "create_particleman"

#ifdef _WIN32
#define PARTICLEMAN_DLLNAME "cl_dlls/particleman.dll"
#elif defined(OSX)
#define PARTICLEMAN_DLLNAME "cl_dlls/particleman.dylib"
#elif defined(LINUX)
#define PARTICLEMAN_DLLNAME "cl_dlls/particleman.so"
#else
#error
#endif

class CBaseParticle;

class IParticleMan : public IBaseInterface
{

protected:
	virtual			~IParticleMan() {}

public:

	virtual void SetUp( cl_enginefunc_t *pEnginefuncs ) = 0;
	virtual void Update ( void ) = 0;
	virtual void SetVariables ( float flGravity, Vector vViewAngles ) = 0;
	virtual void ResetParticles ( void ) = 0;
	virtual void ApplyForce ( Vector vOrigin, Vector vDirection, float flRadius, float flStrength, float flDuration ) = 0;
	virtual void AddCustomParticleClassSize ( unsigned long lSize ) = 0;

	virtual CBaseParticle *CreateParticle( Vector org, Vector normal, model_s * sprite, float size, float brightness, const char *classname  ) = 0;

	virtual char *RequestNewMemBlock( int iSize ) = 0; 

	virtual void CoreInitializeSprite ( CCoreTriangleEffect *pParticle, Vector org, Vector normal, model_s *sprite, float size, float brightness ) = 0;
	virtual void CoreThink( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreDraw(  CCoreTriangleEffect *pParticle ) = 0;
	virtual void CoreAnimate( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreAnimateAndDie( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreExpand ( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreContract ( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreFade ( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreSpin ( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreCalculateVelocity( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreCheckCollision( CCoreTriangleEffect *pParticle, float time ) = 0;
	virtual void CoreTouch ( CCoreTriangleEffect *pParticle, Vector pos, Vector normal, int index ) = 0;
	virtual void CoreDie ( CCoreTriangleEffect *pParticle ) = 0;
	virtual void CoreForce ( CCoreTriangleEffect *pParticle ) = 0;
	virtual bool CoreCheckVisibility ( CCoreTriangleEffect *pParticle ) = 0;
	virtual void SetRender( int iRender ) = 0;
};

extern IParticleMan *g_pParticleMan;

class CBaseParticle : public CCoreTriangleEffect
{
public:
	virtual void Think( float time ){ g_pParticleMan->CoreThink( this, time ); }
	virtual void Draw( void ) { g_pParticleMan->CoreDraw( this ); }
	virtual void Animate( float time ) { g_pParticleMan->CoreAnimate( this, time ); }
	virtual void AnimateAndDie( float time ) { g_pParticleMan->CoreAnimateAndDie( this, time ); }
	virtual void Expand( float time ) { g_pParticleMan->CoreExpand( this, time ); }
	virtual void Contract( float time ) { g_pParticleMan->CoreContract( this, time ); }
	virtual void Fade( float time ) { g_pParticleMan->CoreFade( this, time ); }
	virtual void Spin( float time ) { g_pParticleMan->CoreSpin( this, time ); }
	virtual void CalculateVelocity( float time ) { g_pParticleMan->CoreCalculateVelocity( this, time ); }
	virtual void CheckCollision( float time ) { g_pParticleMan->CoreCheckCollision( this, time ); }
	virtual void Touch(Vector pos, Vector normal, int index) { g_pParticleMan->CoreTouch( this, pos, normal, index ); }
	virtual void Die ( void ) { g_pParticleMan->CoreDie( this ); }
	virtual void Force ( void ) { g_pParticleMan->CoreForce( this ); }
	virtual bool CheckVisibility ( void ) { return g_pParticleMan->CoreCheckVisibility( this ); } 

	virtual void InitializeSprite( Vector org, Vector normal, model_s *sprite, float size, float brightness )
	{
		g_pParticleMan->CoreInitializeSprite ( this, org, normal, sprite, size, brightness );
	}

	void * operator new( size_t size )
	{
	   return( g_pParticleMan->RequestNewMemBlock( size ) );
	}
#ifdef POSIX
	void * operator new( size_t size, const std::nothrow_t&) throw()
	{
	   return( g_pParticleMan->RequestNewMemBlock( size ) );
	}
#endif
};


#endif
