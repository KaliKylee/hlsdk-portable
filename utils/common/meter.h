#ifndef _METER_H_
#define _METER_H_

void MeterStart( int max );
void MeterAdvance( int amt );
void MeterEnd( void );

extern int showmeter;

#endif