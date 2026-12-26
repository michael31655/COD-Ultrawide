// COD Ultrawide test, client side. Only reads: the picture shape, the field of view and
// how many extra cameras are active. The server script shows them. Nothing is changed.
#using scripts\codescripts\struct;

#using scripts\shared\system_shared;

#insert scripts\shared\shared.gsh;

#namespace cod_uw_test;

REGISTER_SYSTEM( "cod_uw_test", &__init__, undefined )

function __init__()
{
	level thread probe( 0 );
}

function probe( localClientNum )
{
	while ( !ClientHasSnapshot( localClientNum ) )
	{
		wait 0.25;
	}

	while ( true )
	{
		SetDvar( "cod_uw_view", ViewAspect( localClientNum ) );
		SetDvar( "cod_uw_fov", GetLocalClientFOV( localClientNum ) );

		cams = 0;
		if ( isdefined( level.camera_ents ) && isdefined( level.camera_ents[ localClientNum ] ) )
		{
			foreach ( ent in level.camera_ents[ localClientNum ] )
			{
				if ( isdefined( ent ) )
				{
					cams++;
				}
			}
		}
		SetDvar( "cod_uw_cams", cams );
		wait 0.5;
	}
}
