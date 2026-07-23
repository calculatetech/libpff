/*
 * Parallel recovery scan test program
 *
 * Copyright (C) 2026, Michael Beutler
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <libpff.h>

static int open_source(
            libpff_file_t **file,
            const char *path )
{
	libpff_error_t *error = NULL;

	if( libpff_file_initialize(
	     file,
	     &error ) != 1 )
	{
		return( -1 );
	}
	return( libpff_file_open(
	         *file,
	         path,
	         LIBPFF_OPEN_READ,
	         &error ) );
}

int main(
     int argc,
     char * const argv[] )
{
	libpff_file_t *first_range_file = NULL;
	libpff_file_t *merged_file      = NULL;
	libpff_file_t *second_range_file = NULL;
	libpff_file_t *serial_file      = NULL;
	libpff_item_t *merged_item      = NULL;
	libpff_item_t *serial_item      = NULL;
	libpff_error_t *error           = NULL;
	intptr_t *scan_results[ 2 ]     = { NULL, NULL };
	size64_t file_size              = 0;
	uint64_t middle_offset          = 0;
	int merged_orphans              = 0;
	int merged_recovered            = 0;
	int orphan_index                = 0;
	int recovered_index             = 0;
	int serial_orphans              = 0;
	int serial_recovered            = 0;
	int result                      = 1;

	if( argc != 2 )
	{
		return( EXIT_FAILURE );
	}
	if( ( open_source( &serial_file, argv[ 1 ] ) != 1 )
	 || ( open_source( &first_range_file, argv[ 1 ] ) != 1 )
	 || ( open_source( &second_range_file, argv[ 1 ] ) != 1 )
	 || ( open_source( &merged_file, argv[ 1 ] ) != 1 ) )
	{
		goto on_error;
	}
	if( libpff_file_get_size(
	     serial_file,
	     &file_size,
	     &error ) != 1 )
	{
		goto on_error;
	}
	middle_offset = ( (uint64_t) file_size / 2 / 4096 ) * 4096;

	if( ( libpff_file_recover_items(
	       serial_file,
	       0,
	       &error ) != 1 )
	 || ( libpff_file_recovery_scan_range(
	       first_range_file,
	       0,
	       0,
	       middle_offset,
	       &( scan_results[ 0 ] ),
	       &error ) != 1 )
	 || ( libpff_file_recovery_scan_range(
	       second_range_file,
	       0,
	       middle_offset,
	       file_size,
	       &( scan_results[ 1 ] ),
	       &error ) != 1 )
	 || ( libpff_file_recover_items_with_scan_results(
	       merged_file,
	       0,
	       scan_results,
	       2,
	       &error ) != 1 ) )
	{
		goto on_error;
	}
	if( ( libpff_file_get_number_of_recovered_items(
	       serial_file,
	       &serial_recovered,
	       &error ) != 1 )
	 || ( libpff_file_get_number_of_orphan_items(
	       serial_file,
	       &serial_orphans,
	       &error ) != 1 )
	 || ( libpff_file_get_number_of_recovered_items(
	       merged_file,
	       &merged_recovered,
	       &error ) != 1 )
	 || ( libpff_file_get_number_of_orphan_items(
	       merged_file,
	       &merged_orphans,
	       &error ) != 1 ) )
	{
		goto on_error;
	}
	if( ( serial_recovered != merged_recovered )
	 || ( serial_orphans != merged_orphans ) )
	{
		fprintf(
		 stderr,
		 "serial recovered=%d orphan=%d, merged recovered=%d orphan=%d\n",
		 serial_recovered,
		 serial_orphans,
		 merged_recovered,
		 merged_orphans );

		goto on_error;
	}
	for( recovered_index = 0;
	     recovered_index < serial_recovered;
	     recovered_index++ )
	{
		uint32_t merged_identifier = 0;
		uint32_t serial_identifier = 0;

		if( ( libpff_file_get_recovered_item_by_index(
		       serial_file,
		       recovered_index,
		       &serial_item,
		       &error ) != 1 )
		 || ( libpff_file_get_recovered_item_by_index(
		       merged_file,
		       recovered_index,
		       &merged_item,
		       &error ) != 1 )
		 || ( libpff_item_get_identifier(
		       serial_item,
		       &serial_identifier,
		       &error ) != 1 )
		 || ( libpff_item_get_identifier(
		       merged_item,
		       &merged_identifier,
		       &error ) != 1 ) )
		{
			goto on_error;
		}
		libpff_item_free(
		 &serial_item,
		 NULL );
		libpff_item_free(
		 &merged_item,
		 NULL );

		if( serial_identifier != merged_identifier )
		{
			fprintf(
			 stderr,
			 "recovered item %d serial=%" PRIu32 ", merged=%" PRIu32 "\n",
			 recovered_index,
			 serial_identifier,
			 merged_identifier );

			goto on_error;
		}
	}
	for( orphan_index = 0;
	     orphan_index < serial_orphans;
	     orphan_index++ )
	{
		uint32_t merged_identifier = 0;
		uint32_t serial_identifier = 0;

		if( ( libpff_file_get_orphan_item_by_index(
		       serial_file,
		       orphan_index,
		       &serial_item,
		       &error ) != 1 )
		 || ( libpff_file_get_orphan_item_by_index(
		       merged_file,
		       orphan_index,
		       &merged_item,
		       &error ) != 1 )
		 || ( libpff_item_get_identifier(
		       serial_item,
		       &serial_identifier,
		       &error ) != 1 )
		 || ( libpff_item_get_identifier(
		       merged_item,
		       &merged_identifier,
		       &error ) != 1 ) )
		{
			goto on_error;
		}
		libpff_item_free(
		 &serial_item,
		 NULL );
		libpff_item_free(
		 &merged_item,
		 NULL );

		if( serial_identifier != merged_identifier )
		{
			fprintf(
			 stderr,
			 "orphan item %d serial=%" PRIu32 ", merged=%" PRIu32 "\n",
			 orphan_index,
			 serial_identifier,
			 merged_identifier );

			goto on_error;
		}
	}
	result = 0;

on_error:
	libpff_file_recovery_scan_result_free(
	 &( scan_results[ 0 ] ),
	 NULL );
	libpff_file_recovery_scan_result_free(
	 &( scan_results[ 1 ] ),
	 NULL );
	libpff_item_free(
	 &serial_item,
	 NULL );
	libpff_item_free(
	 &merged_item,
	 NULL );
	libpff_file_free(
	 &serial_file,
	 NULL );
	libpff_file_free(
	 &first_range_file,
	 NULL );
	libpff_file_free(
	 &second_range_file,
	 NULL );
	libpff_file_free(
	 &merged_file,
	 NULL );

	return( result );
}
