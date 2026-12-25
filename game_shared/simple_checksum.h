#ifndef _SIMPLE_CHECKSUM_H_
#define _SIMPLE_CHECKSUM_H_

inline unsigned int ComputeSimpleChecksum( const unsigned char *dataPointer, int dataLength )
{
	unsigned int checksum = 0;

	for( int i=1; i<=dataLength; ++i )
	{
		checksum += (*dataPointer) * i;
		++dataPointer;
	}

	return checksum;
}

#endif
