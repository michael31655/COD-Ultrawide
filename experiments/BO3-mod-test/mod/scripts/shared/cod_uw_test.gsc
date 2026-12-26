// COD Ultrawide test 3, server side. Compares the game's settings between the last two different maps,
// so we can see what changes between a stretched scene and a correct one. Also tries one setting.
#using scripts\codescripts\struct;

#using scripts\shared\callbacks_shared;
#using scripts\shared\system_shared;

#insert scripts\shared\shared.gsh;

#using scripts\shared\cod_uw_names;

#namespace cod_uw_test;

#define UW_MAX_LINES 18
#define UW_MAX_NOTES 80
#define UW_RATIO "r_extracam_custom_aspectratio"

REGISTER_SYSTEM( "cod_uw_test", &__init__, undefined )

function __init__()
{
	callback::on_spawned( &on_player_spawned );
}

function on_player_spawned()
{
	if ( isdefined( self.uw_started ) || !IsPlayer( self ) )
	{
		return;
	}
	self.uw_started = true;
	SetDvar( "logfile", 2 ); // asks the game to write its console log to the mod's folder
	self thread run();
}

function make_elem( x, y, size )
{
	elem = NewClientHudElem( self );
	elem.elemType = "font";
	elem.font = "default";
	elem.fontscale = size;
	elem.x = x;
	elem.y = y;
	elem.alignX = "left";
	elem.alignY = "top";
	elem.horzAlign = "left";
	elem.vertAlign = "top";
	elem.color = ( 0.4, 1, 0.4 );
	elem.alpha = 1;
	elem.foreground = true;
	return elem;
}

// Shown as a normal game message, which may also reach the game's own log. PrintLn is for developers only.
function note( text )
{
	IPrintLn( "CODUW " + text );
}

function read_group( names )
{
	values = [];
	foreach ( name in names )
	{
		value = GetDvarString( name );
		if ( value == "" )
		{
			value = "~";
		}
		values[ values.size ] = GetSubStr( value, 0, 24 );
	}
	return values;
}

function run()
{
	self endon( "disconnect" );

	map = ToLower( GetDvarString( "mapname" ) );
	title = self make_elem( 20, 60, 1.5 );
	title SetText( "COD ULTRAWIDE TEST 3   " + map );
	status = self make_elem( 20, 80, 1.5 );
	status SetText( "Reading settings, please wait" );
	wait 12; // let the level settle

	previous = GetDvarString( "cod_uw_map" );
	compare = ( previous != "" && previous != map );
	groups = cod_uw_names::groups();
	different = [];
	for ( i = 0; i < groups.size; i++ )
	{
		names = StrTok( groups[ i ], " " );
		first = read_group( names );
		wait 0.1;
		second = read_group( names );
		old = StrTok( GetDvarString( "cod_uw_g" + i ), ";" );
		joined = "";
		for ( j = 0; j < names.size; j++ )
		{
			joined += second[ j ] + ";";
			// Skip values that never sit still.
			if ( compare && old.size == names.size && first[ j ] == second[ j ] && old[ j ] != second[ j ] )
			{
				different[ different.size ] = names[ j ] + ": " + old[ j ] + " > " + second[ j ];
			}
		}
		SetDvar( "cod_uw_g" + i, joined );
	}
	SetDvar( "cod_uw_map", map );

	note( "map " + map + " view " + GetDvarString( "cod_uw_view" ) + " fov " + GetDvarString( "cod_uw_fov" ) + " cameras " + GetDvarString( "cod_uw_cams" ) );
	if ( !compare )
	{
		status SetText( "Settings saved. Now go to the other place without closing the game" );
	}
	else
	{
		status SetText( different.size + " settings differ from " + previous );
		for ( i = 0; i < different.size && i < UW_MAX_NOTES; i++ )
		{
			note( different[ i ] );
			if ( i < UW_MAX_LINES )
			{
				line = self make_elem( 20, 102 + i * 14, 1.1 );
				line SetText( different[ i ] );
			}
			wait 0.05;
		}
	}

	if ( IsSubStr( map, "cp_sh_" ) )
	{
		self try_ratio( status );
	}
}

// The first mission's own script changes this setting for a security camera. See if it matters here.
function try_ratio( status )
{
	wait 12;
	original = GetDvarFloat( UW_RATIO, -1 );
	for ( n = 0; n < 3; n++ )
	{
		status SetText( "TRYING A FIX NOW - does the room look right?" );
		status.color = ( 1, 0.9, 0.2 );
		SetDvar( UW_RATIO, 3.5556 );
		wait 6;
		SetDvar( UW_RATIO, original );
		status SetText( "Fix is off again" );
		status.color = ( 0.4, 1, 0.4 );
		wait 6;
	}
	status SetText( "Test finished" );
	note( "ratio test finished" );
}
