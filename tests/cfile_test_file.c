/*
 * Library file type test program
 *
 * Copyright (C) 2008-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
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

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>
#include <wide_string.h>

#if defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ ) && !defined( __clang__ ) && !defined( __CYGWIN__ )
#define HAVE_CFILE_TEST_FUNCTION_HOOK	1
#endif

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK )
#if !defined( __USE_GNU )
#define __USE_GNU
#define CFILE_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>

#if defined( CFILE_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef CFILE_TEST_DEFINITION_GNU
#endif
#endif /* defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) */

#if defined( HAVE_ERRNO_H )
#include <errno.h>
#endif

#if defined( WINAPI )
#include <winioctl.h>

#elif defined( HAVE_CYGWIN_FS_H )
#include <cygwin/fs.h>

#elif defined( HAVE_LINUX_FS_H )
/* Required for Linux platforms that use a sizeof( u64 )
 * in linux/fs.h but have no typedef of it
 */
#if !defined( HAVE_U64 )
typedef size_t u64;
#endif

#include <linux/fs.h>

#else

#if defined( HAVE_SYS_DISK_H )
#include <sys/disk.h>
#endif

#if defined( HAVE_SYS_DISKLABEL_H )
#include <sys/disklabel.h>
#endif

#endif

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && defined( __GLIBC__ )
#include <stdarg.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_SYS_IOCTL_H )
#include <sys/ioctl.h>
#endif

#if defined( HAVE_SYS_STAT_H )
#include <sys/stat.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "cfile_test_functions.h"
#include "cfile_test_getopt.h"
#include "cfile_test_libcerror.h"
#include "cfile_test_libcfile.h"
#include "cfile_test_macros.h"
#include "cfile_test_memory.h"

#include "../libcfile/libcfile_file.h"

#if defined( HAVE_WIDE_SYSTEM_CHARACTER ) && SIZEOF_WCHAR_T != 2 && SIZEOF_WCHAR_T != 4
#error Unsupported size of wchar_t
#endif

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK )

static off_t (*cfile_test_real_lseek)(int, off_t, int) = NULL;
int cfile_test_lseek_attempts_before_fail              = -1;

/* Custom lseek for testing error cases
 * Returns the resulting offset if successful or -1 on error
 */
off_t lseek(
       int file_descriptor,
       off_t offset,
       int whence )
{
	off_t result = 0;

	if( cfile_test_real_lseek == NULL )
	{
		cfile_test_real_lseek = dlsym(
		                         RTLD_NEXT,
		                         "lseek" );

		if( cfile_test_real_lseek == NULL )
		{
			return( (off_t) -1 );
		}
	}
	if( cfile_test_lseek_attempts_before_fail == 0 )
	{
		cfile_test_lseek_attempts_before_fail = -1;
		errno                                 = EIO;

		return( (off_t) -1 );
	}
	else if( cfile_test_lseek_attempts_before_fail > 0 )
	{
		cfile_test_lseek_attempts_before_fail--;
	}
	result = cfile_test_real_lseek(
	          file_descriptor,
	          offset,
	          whence );

	return( result );
}

#if defined( __GLIBC__ )

static int (*cfile_test_real_ioctl)(int, unsigned long int, ...) = NULL;
int cfile_test_ioctl_attempts_before_succeed                     = -1;
uint64_t cfile_test_ioctl_return_data_64bit                      = 0;
uint32_t cfile_test_ioctl_return_data_32bit                      = 0;
size_t cfile_test_ioctl_return_data_size                         = 0;

/* Custom ioctl for testing device IO control cases
 * Returns 0 if successful or -1 on error
 */
int ioctl(
     int file_descriptor,
     unsigned long int request,
     ... )
{
	va_list argument_list;

	void *data = NULL;
	int result = 0;

	if( cfile_test_real_ioctl == NULL )
	{
		cfile_test_real_ioctl = dlsym(
		                         RTLD_NEXT,
		                         "ioctl" );

		if( cfile_test_real_ioctl == NULL )
		{
			return( -1 );
		}
	}
	va_start(
	 argument_list,
	 request );

	data = va_arg(
	        argument_list,
	        void * );

	va_end(
	 argument_list );

	if( cfile_test_ioctl_attempts_before_succeed == 0 )
	{
		cfile_test_ioctl_attempts_before_succeed = -1;

		if( data != NULL )
		{
			if( cfile_test_ioctl_return_data_size == 8 )
			{
				*( (uint64_t *) data ) = cfile_test_ioctl_return_data_64bit;
			}
			else if( cfile_test_ioctl_return_data_size == 4 )
			{
				*( (uint32_t *) data ) = cfile_test_ioctl_return_data_32bit;
			}
		}
		return( 0 );
	}
	else if( cfile_test_ioctl_attempts_before_succeed > 0 )
	{
		cfile_test_ioctl_attempts_before_succeed--;
	}
	result = cfile_test_real_ioctl(
	          file_descriptor,
	          request,
	          data );

	return( result );
}

#endif /* defined( __GLIBC__ ) */

#endif /* defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) */

/* Define to make cfile_test_file generate verbose output
#define CFILE_TEST_FILE_VERBOSE
 */

/* Creates and opens a source file
 * Returns 1 if successful or -1 on error
 */
int cfile_test_file_open_source(
     libcfile_file_t **file,
     const system_character_t *source,
     libcerror_error_t **error )
{
	static char *function = "cfile_test_file_open_source";
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( source == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid source.",
		 function );

		return( -1 );
	}
	if( libcfile_file_initialize(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize file.",
		 function );

		goto on_error;
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libcfile_file_open_wide(
	          *file,
	          source,
	          LIBCFILE_OPEN_READ,
	          error );
#else
	result = libcfile_file_open(
	          *file,
	          source,
	          LIBCFILE_OPEN_READ,
	          error );
#endif
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file != NULL )
	{
		libcfile_file_free(
		 file,
		 NULL );
	}
	return( -1 );
}

/* Closes and frees a source file
 * Returns 1 if successful or -1 on error
 */
int cfile_test_file_close_source(
     libcfile_file_t **file,
     libcerror_error_t **error )
{
	static char *function = "cfile_test_file_close_source";
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libcfile_file_close(
	     *file,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close file.",
		 function );

		result = -1;
	}
	if( libcfile_file_free(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free file.",
		 function );

		result = -1;
	}
	return( result );
}

/* Tests the libcfile_file_initialize function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libcfile_file_t *file           = NULL;
	int result                      = 0;

#if defined( HAVE_CFILE_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int test_number                 = 0;

#if defined( OPTIMIZATION_DISABLED )
	int number_of_memset_fail_tests = 1;
#endif
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) */

	/* Test regular cases
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_initialize(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	file = (libcfile_file_t *) 0x12345678UL;

	result = libcfile_file_initialize(
	          &file,
	          &error );

	file = NULL;

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_CFILE_TEST_MEMORY )
	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libcfile_file_initialize with malloc failing
		 */
		cfile_test_malloc_attempts_before_fail = test_number;

		result = libcfile_file_initialize(
		          &file,
		          &error );

		if( cfile_test_malloc_attempts_before_fail != -1 )
		{
			cfile_test_malloc_attempts_before_fail = -1;

			if( file != NULL )
			{
				libcfile_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#if defined( OPTIMIZATION_DISABLED )

	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libcfile_file_initialize with memset failing
		 */
		cfile_test_memset_attempts_before_fail = test_number;

		result = libcfile_file_initialize(
		          &file,
		          &error );

		if( cfile_test_memset_attempts_before_fail != -1 )
		{
			cfile_test_memset_attempts_before_fail = -1;

			if( file != NULL )
			{
				libcfile_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( OPTIMIZATION_DISABLED ) */
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_free function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_free(
     void )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *file                = NULL;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Test error cases
	 */
	result = libcfile_file_free(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test free on an open file with block data
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* An empty file has a size of 0 which is a multiple of 512
		 */
		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}
	else
	{
		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test free where closing the file fails
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Set an invalid handle to cause the close on free to fail
	 */
	( (libcfile_internal_file_t *) file )->handle = NULL;

	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );
#else
	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "memory_copy",
	 memory_copy(
	  narrow_temporary_filename,
	  "cfile_test_XXXXXX",
	  18 ) );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Close the file descriptor to cause the close on free to fail
		 */
		close(
		 ( (libcfile_internal_file_t *) file )->descriptor );

		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( WINAPI ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_write_buffer function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_write_buffer(
     void )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	uint8_t buffer[ 32 ] = {
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
		'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5' };

	libcerror_error_t *error = NULL;
	libcfile_file_t *file    = NULL;
	off64_t offset           = 0;
	ssize_t write_count      = 0;
	int result               = 0;
	int with_temporary_file  = 0;

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test regular cases
		 */
		write_count = libcfile_file_write_buffer(
		               file,
		               buffer,
		               32,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 32 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test overwriting within the existing file size
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          0,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		write_count = libcfile_file_write_buffer(
		               file,
		               buffer,
		               16,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 16 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test write with a closed file handle or descriptor
		 */
#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) file )->descriptor );
#endif

		write_count = libcfile_file_write_buffer(
		               file,
		               buffer,
		               32,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif
	}
	/* Test error cases
	 */
	write_count = libcfile_file_write_buffer(
	               NULL,
	               buffer,
	               32,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	if( with_temporary_file != 0 )
	{
		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_write_buffer_with_error_code function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_write_buffer_with_error_code(
     void )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	uint8_t buffer[ 32 ] = {
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
		'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5' };

	libcerror_error_t *error = NULL;
	libcfile_file_t *file    = NULL;
	ssize_t write_count      = 0;
	uint32_t error_code      = 0;
	int result               = 0;
	int with_temporary_file  = 0;

#if defined( WINAPI )
	HANDLE file_handle       = INVALID_HANDLE_VALUE;
#else
	int file_descriptor      = -1;
#endif

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test regular cases
		 */
		write_count = libcfile_file_write_buffer_with_error_code(
		               file,
		               buffer,
		               32,
		               &error_code,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 32 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test error cases
	 */
	write_count = libcfile_file_write_buffer_with_error_code(
	               NULL,
	               buffer,
	               0,
	               &error_code,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	file_handle = ( (libcfile_internal_file_t *) file )->handle;

	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
	file_descriptor = ( (libcfile_internal_file_t *) file )->descriptor;

	( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif

	write_count = libcfile_file_write_buffer_with_error_code(
	               file,
	               buffer,
	               0,
	               &error_code,
	               &error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = file_handle;
#else
	( (libcfile_internal_file_t *) file )->descriptor = file_descriptor;
#endif

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libcfile_file_write_buffer_with_error_code(
	               file,
	               NULL,
	               0,
	               &error_code,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libcfile_file_write_buffer_with_error_code(
	               file,
	               buffer,
	               (size_t) SSIZE_MAX + 1,
	               &error_code,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libcfile_file_write_buffer_with_error_code(
	               file,
	               buffer,
	               0,
	               NULL,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	if( with_temporary_file != 0 )
	{
		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test write buffer with error code on a closed file
	 */
	write_count = libcfile_file_write_buffer_with_error_code(
	               file,
	               buffer,
	               0,
	               &error_code,
	               &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_seek_offset function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_seek_offset(
     libcfile_file_t *file )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *test_file           = NULL;
	size64_t file_size                   = 0;
	off64_t offset                       = 0;
	off64_t seek_offset                  = 0;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: 0 and whence: SEEK_SET
	 */
	seek_offset = 0;

	offset = libcfile_file_seek_offset(
	          file,
	          seek_offset,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <file_size> and whence: SEEK_SET
	 */
	seek_offset = (off64_t) file_size;

	offset = libcfile_file_seek_offset(
	          file,
	          seek_offset,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <file_size / 5> and whence: SEEK_SET
	 */
	seek_offset = (off64_t) ( file_size / 5 );

	offset = libcfile_file_seek_offset(
	          file,
	          seek_offset,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <file_size / 5> and whence: SEEK_CUR
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          seek_offset,
	          SEEK_CUR,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset + seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <-1 * (file_size / 5)> and whence: SEEK_CUR
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          -1 * seek_offset,
	          SEEK_CUR,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <file_size + 987> and whence: SEEK_SET
	 */
	seek_offset = (off64_t) ( file_size + 987 );

	offset = libcfile_file_seek_offset(
	          file,
	          seek_offset,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: 0 and whence: SEEK_CUR
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_CUR,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: 0 and whence: SEEK_END
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_END,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) file_size );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <-1 * (file_size / 4)> and whence: SEEK_END
	 */
	seek_offset = (off64_t) ( file_size / 4 );

	offset = libcfile_file_seek_offset(
	          file,
	          -1 * seek_offset,
	          SEEK_END,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) file_size - seek_offset );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: 542 and whence: SEEK_END
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          542,
	          SEEK_END,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) file_size + 542 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with offset: <-1 * file_size> and whence: SEEK_END
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          -1 * file_size,
	          SEEK_END,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	offset = libcfile_file_seek_offset(
	          NULL,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test seek offset with offset: -987 and whence: SEEK_SET
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          -987,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test seek offset with offset: <1 * (file_size + 542)> and whence: SEEK_END
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          -1 * ( file_size + 542 ),
	          SEEK_END,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test seek offset with offset: 0 and whence: UNKNOWN (88)
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          88,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &test_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "test_file",
	 test_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset on a closed file
	 */
	offset = libcfile_file_seek_offset(
	          test_file,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libcfile_file_free(
	          &test_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "test_file",
	 test_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek offset with a closed file handle or descriptor
	 */
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &test_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "test_file",
		 test_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          test_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		/* Test seek offset with asynchronous IO enabled
		 */
		( (libcfile_internal_file_t *) test_file )->use_asynchronous_io = 1;

		seek_offset = libcfile_file_seek_offset(
		               test_file,
		               16,
		               SEEK_SET,
		               &error );

		( (libcfile_internal_file_t *) test_file )->use_asynchronous_io = 0;

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "seek_offset",
		 seek_offset,
		 (int64_t) 16 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		CloseHandle(
		 ( (libcfile_internal_file_t *) test_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) test_file )->descriptor );
#endif

		seek_offset = libcfile_file_seek_offset(
		               test_file,
		               16,
		               SEEK_SET,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "seek_offset",
		 seek_offset,
		 (int64_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) test_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) test_file )->descriptor = -1;
#endif

		result = libcfile_file_free(
		          &test_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "test_file",
		 test_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( test_file != NULL )
	{
		libcfile_file_free(
		 &test_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_resize function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_resize(
     void )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	uint8_t buffer[ 32 ] = {
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
		'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5' };

	libcerror_error_t *error       = NULL;
	libcfile_file_t *bad_file      = NULL;
	libcfile_file_t *closed_file   = NULL;
	libcfile_file_t *file          = NULL;
	libcfile_file_t *readonly_file = NULL;
	ssize_t write_count            = 0;
	int result                     = 0;
	int with_temporary_file        = 0;

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		write_count = libcfile_file_write_buffer(
		               file,
		               buffer,
		               32,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 32 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test regular cases
		 */
		result = libcfile_file_resize(
		          file,
		          16,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && !defined( WINAPI )
		/* Test resize with lseek failing after ftruncate
		 */
		cfile_test_lseek_attempts_before_fail = 0;

		result = libcfile_file_resize(
		          file,
		          16,
		          &error );

		if( cfile_test_lseek_attempts_before_fail != -1 )
		{
			cfile_test_lseek_attempts_before_fail = -1;
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && !defined( WINAPI ) */
	}
	/* Test error cases
	 */
	/* Test resize on a closed file
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_resize(
	          closed_file,
	          16,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( with_temporary_file != 0 )
	{
		/* Test resize on a file opened for read only
		 */
		result = libcfile_file_initialize(
		          &readonly_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "readonly_file",
		 readonly_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          readonly_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_resize(
		          readonly_file,
		          32,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		result = libcfile_file_close(
		          readonly_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_free(
		          &readonly_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "readonly_file",
		 readonly_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}

	result = libcfile_file_resize(
	          NULL,
	          16,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_resize(
	          file,
	          (size64_t) INT64_MAX + 1,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	if( with_temporary_file != 0 )
	{
		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test resize with a closed file handle or descriptor
	 */
	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          bad_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) bad_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) bad_file )->descriptor );
#endif

		result = libcfile_file_resize(
		          bad_file,
		          (size64_t) 32,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) bad_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) bad_file )->descriptor = -1;
#endif

		result = libcfile_file_free(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Clean up
	 */
	if( with_temporary_file != 0 )
	{
		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && !defined( WINAPI )
	cfile_test_lseek_attempts_before_fail = -1;
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( bad_file != NULL )
	{
		libcfile_file_free(
		 &bad_file,
		 NULL );
	}
	if( readonly_file != NULL )
	{
		libcfile_file_free(
		 &readonly_file,
		 NULL );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_open functions
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_open(
     const system_character_t *source )
{
	char narrow_source[ 256 ];

	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *file                = NULL;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Initialize test
	 */
	result = cfile_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libcfile_file_open(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_open(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		/* Test opening with read/write access
		 */
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test opening with read/write and truncate access
		 */
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE_TRUNCATE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test error cases
		 */
#if !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ )
		if( geteuid() != 0 )
		{
			/* Test opening a file without access permission
			 */
			chmod(
			 narrow_temporary_filename,
			 0 );

			result = libcfile_file_open(
			          file,
			          narrow_temporary_filename,
			          LIBCFILE_OPEN_READ,
			          &error );

			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );

			chmod(
			 narrow_temporary_filename,
			 S_IRUSR | S_IWUSR );
		}
#endif /* !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ ) */

		/* Test opening a non-existent file
		 */
		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;

		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	/* Test opening a directory
	 */
	result = libcfile_file_open(
	          file,
	          ".",
	          LIBCFILE_OPEN_READ_WRITE,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	/* Test opening a file in a non-existent directory
	 */
	result = libcfile_file_open(
	          file,
	          "bogus_directory\\bogus",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a file with an invalid filename
	 */
	result = libcfile_file_open(
	          file,
	          "bogus*file",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a \\.\Z:\ path (not treated as a device filename)
	 */
	result = libcfile_file_open(
	          file,
	          "\\\\.\\Z:\\",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a Windows device filename
	 */
	result = libcfile_file_open(
	          file,
	          "\\\\.\\NUL",
	          LIBCFILE_OPEN_READ,
	          &error );

	if( result == -1 )
	{
		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( WINAPI ) */

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_open_with_error_code functions
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_open_with_error_code(
     const system_character_t *source )
{
	char narrow_source[ 256 ];

	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *file                = NULL;
	uint32_t error_code                  = 0;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Initialize test
	 */
	result = cfile_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	/* Test regular cases
	 */
	result = libcfile_file_open_with_error_code(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_open_with_error_code(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( with_temporary_file != 0 )
	{
#if !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ )
		if( geteuid() != 0 )
		{
			/* Test opening a file without access permission
			 */
			chmod(
			 narrow_temporary_filename,
			 0 );

			result = libcfile_file_open_with_error_code(
			          file,
			          narrow_temporary_filename,
			          LIBCFILE_OPEN_READ,
			          &error_code,
			          &error );

			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );

			chmod(
			 narrow_temporary_filename,
			 S_IRUSR | S_IWUSR );
		}
#endif /* !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ ) */

		/* Test opening a non-existent file
		 */
		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;

		result = libcfile_file_open_with_error_code(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error_code,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}

	/* Test error cases
	 */
	result = libcfile_file_open_with_error_code(
	          NULL,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_with_error_code(
	          file,
	          NULL,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_with_error_code(
	          file,
	          narrow_source,
	          0,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_with_error_code(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && !defined( WINAPI ) && defined( OPTIMIZATION_DISABLED )

	/* Test libcfile_file_open_with_error_code with memset failing in get_size
	 */
	cfile_test_memset_attempts_before_fail = 0;

	result = libcfile_file_open_with_error_code(
	          file,
	          narrow_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	if( cfile_test_memset_attempts_before_fail != -1 )
	{
		cfile_test_memset_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && !defined( WINAPI ) && defined( OPTIMIZATION_DISABLED ) */

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libcfile_file_open_wide functions
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_open_wide(
     const system_character_t *source )
{
	wchar_t wide_source[ 256 ];

	wchar_t wide_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error              = NULL;
	libcfile_file_t *file                 = NULL;
	int result                            = 0;
	int with_temporary_file               = 0;

	/* Initialize test
	 */
	result = cfile_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libcfile_file_open_wide(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_open_wide(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename_wide(
	          wide_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		/* Test opening with read/write access
		 */
		result = libcfile_file_open_wide(
		          file,
		          wide_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test opening with write access
		 */
		result = libcfile_file_open_wide(
		          file,
		          wide_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test opening with read/write and truncate access
		 */
		result = libcfile_file_open_wide(
		          file,
		          wide_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE_TRUNCATE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test opening a non-existent file
		 */
		result = libcfile_file_remove_wide(
		          wide_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;

		result = libcfile_file_open_wide(
		          file,
		          wide_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	/* Test opening a directory
	 */
	result = libcfile_file_open_wide(
	          file,
	          L".",
	          LIBCFILE_OPEN_READ_WRITE,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	/* Test opening a file in a non-existent directory
	 */
	result = libcfile_file_open_wide(
	          file,
	          L"bogus_directory\\bogus",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a file with an invalid filename
	 */
	result = libcfile_file_open_wide(
	          file,
	          L"bogus*file",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a \\.\Z:\ path (not treated as a device filename)
	 */
	result = libcfile_file_open_wide(
	          file,
	          L"\\\\.\\Z:\\",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test opening a Windows device filename
	 */
	result = libcfile_file_open_wide(
	          file,
	          L"\\\\.\\NUL",
	          LIBCFILE_OPEN_READ,
	          &error );

	if( result == -1 )
	{
		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( WINAPI ) */

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove_wide(
		 wide_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_open_wide_with_error_code functions
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_open_wide_with_error_code(
     const system_character_t *source )
{
	wchar_t wide_source[ 256 ];

	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	wchar_t wide_temporary_filename[ 18 ];

#if !defined( WINAPI )
	wchar_t invalid_wide_filename[ 2 ]   = { (wchar_t) 0xd800, 0 };
#endif
	libcerror_error_t *error             = NULL;
	libcfile_file_t *file                = NULL;
	uint32_t error_code                  = 0;
	int result                           = 0;
	int temporary_filename_index         = 0;
	int with_temporary_file              = 0;

	/* Initialize test
	 */
	result = cfile_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	for( temporary_filename_index = 0;
	     temporary_filename_index < 18;
	     temporary_filename_index++ )
	{
		wide_temporary_filename[ temporary_filename_index ] = (wchar_t) narrow_temporary_filename[ temporary_filename_index ];
	}
	/* Test regular cases
	 */
	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( with_temporary_file != 0 )
	{
#if !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ )
		if( geteuid() != 0 )
		{
			/* Test opening a file without access permission
			 */
			chmod(
			 narrow_temporary_filename,
			 0 );

			result = libcfile_file_open_wide_with_error_code(
			          file,
			          wide_temporary_filename,
			          LIBCFILE_OPEN_READ,
			          &error_code,
			          &error );

			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );

			chmod(
			 narrow_temporary_filename,
			 S_IRUSR | S_IWUSR );
		}
#endif /* !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( __MINGW32__ ) */

		/* Test opening a non-existent file
		 */
		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;

		result = libcfile_file_open_wide_with_error_code(
		          file,
		          wide_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error_code,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if !defined( WINAPI )
	/* Test opening a file with an invalid wide character filename
	 */
	result = libcfile_file_open_wide_with_error_code(
	          file,
	          invalid_wide_filename,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );
#endif /* !defined( WINAPI ) */

	/* Test error cases
	 */
	result = libcfile_file_open_wide_with_error_code(
	          NULL,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_wide_with_error_code(
	          file,
	          NULL,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          0,
	          &error_code,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && !defined( WINAPI )

	/* Test libcfile_file_open_wide_with_error_code with malloc failing
	 */
	cfile_test_malloc_attempts_before_fail = 0;

	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	if( cfile_test_malloc_attempts_before_fail != -1 )
	{
		cfile_test_malloc_attempts_before_fail = -1;

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( OPTIMIZATION_DISABLED )

	/* Test libcfile_file_open_wide_with_error_code with memset failing in get_size
	 */
	cfile_test_memset_attempts_before_fail = 0;

	result = libcfile_file_open_wide_with_error_code(
	          file,
	          wide_source,
	          LIBCFILE_OPEN_READ,
	          &error_code,
	          &error );

	if( cfile_test_memset_attempts_before_fail != -1 )
	{
		cfile_test_memset_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( OPTIMIZATION_DISABLED ) */
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && !defined( WINAPI ) */

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
#if defined( HAVE_CFILE_TEST_MEMORY ) && !defined( WINAPI )
	cfile_test_malloc_attempts_before_fail = -1;
	cfile_test_memset_attempts_before_fail = -1;
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Tests the libcfile_file_close function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_close(
     void )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *file                = NULL;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Test regular cases
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_close(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test close on an invalid handle or already closed descriptor
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = NULL;

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Restore the handle state
	 */
	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;

	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#else
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		close(
		 ( (libcfile_internal_file_t *) file )->descriptor );

		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* Restore the descriptor state
		 */
		( (libcfile_internal_file_t *) file )->descriptor = -1;

		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}
	else
	{
		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( WINAPI ) */

	/* Test close with block data
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "memory_copy",
	 memory_copy(
	  narrow_temporary_filename,
	  "cfile_test_XXXXXX",
	  18 ) );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* An empty file has a size of 0 which is a multiple of 512
		 */
		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
		cfile_test_memset_attempts_before_fail = 0;

		result = libcfile_file_close(
		          file,
		          &error );

		if( cfile_test_memset_attempts_before_fail != -1 )
		{
			cfile_test_memset_attempts_before_fail = -1;

			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#else
		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_open and libcfile_file_close functions
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_open_close(
     const system_character_t *source )
{
	libcerror_error_t *error = NULL;
	libcfile_file_t *file    = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libcfile_file_open_wide(
	          file,
	          source,
	          LIBCFILE_OPEN_READ,
	          &error );
#else
	result = libcfile_file_open(
	          file,
	          source,
	          LIBCFILE_OPEN_READ,
	          &error );
#endif

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close a second time to validate clean up on close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libcfile_file_open_wide(
	          file,
	          source,
	          LIBCFILE_OPEN_READ,
	          &error );
#else
	result = libcfile_file_open(
	          file,
	          source,
	          LIBCFILE_OPEN_READ,
	          &error );
#endif

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_close(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libcfile_file_free(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libcfile_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_read_buffer function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_read_buffer(
     libcfile_file_t *file )
{
	uint8_t buffer[ 32 ];

	libcerror_error_t *error = NULL;
	size64_t file_size       = 0;
	ssize_t read_count       = 0;
	off64_t offset           = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( file_size < 32 )
	{
		return( 1 );
	}
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_count = libcfile_file_read_buffer(
	              file,
	              buffer,
	              32,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 32 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	read_count = libcfile_file_read_buffer(
	              NULL,
	              buffer,
	              32,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) && defined( WINAPI )

/* Tests the libcfile_internal_file_read_buffer_at_offset_with_error_code function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_internal_file_read_buffer_at_offset_with_error_code(
     libcfile_file_t *file )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	uint8_t buffer[ 32 ];
	uint8_t write_buffer[ 32 ]           = {
		'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
		'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5' };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *async_file          = NULL;
	libcfile_file_t *closed_file         = NULL;
	HANDLE file_handle                   = INVALID_HANDLE_VALUE;
	size64_t file_size                   = 0;
	ssize_t read_count                   = 0;
	ssize_t write_count                  = 0;
	off64_t offset                       = 0;
	uint32_t error_code                  = 0;
	int result                           = 0;
	int with_temporary_file              = 0;

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( file_size < 32 )
	{
		return( 1 );
	}
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              buffer,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 32 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test asynchronous IO read and EOF handling
	 */
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &async_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "async_file",
		 async_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          async_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		write_count = libcfile_file_write_buffer(
		               async_file,
		               write_buffer,
		               32,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 32 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          async_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		file_handle = CreateFileA(
		               (LPCSTR) narrow_temporary_filename,
		               GENERIC_READ,
		               FILE_SHARE_READ | FILE_SHARE_WRITE,
		               NULL,
		               OPEN_EXISTING,
		               FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
		               NULL );

		CFILE_TEST_ASSERT_NOT_EQUAL_INTPTR(
		 "file_handle",
		 (intptr_t) file_handle,
		 (intptr_t) INVALID_HANDLE_VALUE );

		( (libcfile_internal_file_t *) async_file )->handle              = file_handle;
		( (libcfile_internal_file_t *) async_file )->use_asynchronous_io = 1;
		( (libcfile_internal_file_t *) async_file )->size                = 32;

		read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
		              (libcfile_internal_file_t *) async_file,
		              0,
		              buffer,
		              32,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 32 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test reading at EOF with overlapped IO (ERROR_HANDLE_EOF)
		 */
		read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
		              (libcfile_internal_file_t *) async_file,
		              32,
		              buffer,
		              32,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          async_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_free(
		          &async_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "async_file",
		 async_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}

	/* Test error cases
	 */
	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              NULL,
	              0,
	              buffer,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) file,
	              -1,
	              buffer,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              NULL,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              buffer,
	              32,
	              NULL,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test read buffer with error code on a closed file
	 */
	read_count = libcfile_internal_file_read_buffer_at_offset_with_error_code(
	              (libcfile_internal_file_t *) closed_file,
	              0,
	              buffer,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( async_file != NULL )
	{
		libcfile_file_free(
		 &async_file,
		 NULL );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) && defined( WINAPI ) */

/* Tests the libcfile_file_read_buffer_with_error_code function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_read_buffer_with_error_code(
     libcfile_file_t *file )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	uint8_t buffer[ 32 ];
	uint8_t read_buffer[ 4096 ]          = { 0 };
	uint8_t write_buffer[ 1024 ]         = { 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *closed_file         = NULL;
	libcfile_file_t *test_file           = NULL;
	uint8_t *block_data                  = NULL;
	size64_t file_size                   = 0;
	ssize_t expected_read_count          = 0;
	ssize_t read_count                   = 0;
	ssize_t write_count                  = 0;
	off64_t offset                       = 0;
	uint32_t error_code                  = 0;
	int result                           = 0;
	int with_temporary_file              = 0;

#if defined( WINAPI )
	LARGE_INTEGER large_integer_offset;
	HANDLE file_handle                   = INVALID_HANDLE_VALUE;
#else
	int file_descriptor                  = -1;
#endif /* defined( WINAPI ) */

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( file_size < 32 )
	{
		return( 1 );
	}
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_count = libcfile_file_read_buffer_with_error_code(
	              file,
	              buffer,
	              32,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 32 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	read_count = libcfile_file_read_buffer_with_error_code(
	              NULL,
	              buffer,
	              0,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	file_handle = ( (libcfile_internal_file_t *) file )->handle;

	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
	file_descriptor = ( (libcfile_internal_file_t *) file )->descriptor;

	( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif

	read_count = libcfile_file_read_buffer_with_error_code(
	              file,
	              buffer,
	              0,
	              &error_code,
	              &error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = file_handle;
#else
	( (libcfile_internal_file_t *) file )->descriptor = file_descriptor;
#endif

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_file_read_buffer_with_error_code(
	              file,
	              NULL,
	              0,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_file_read_buffer_with_error_code(
	              file,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_file_read_buffer_with_error_code(
	              file,
	              buffer,
	              0,
	              NULL,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test an aligned block data read that fails with a closed file handle or descriptor
	 */
	result = libcfile_file_initialize(
	          &test_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "test_file",
	 test_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_open(
		          test_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		write_count = libcfile_file_write_buffer(
		               test_file,
		               write_buffer,
		               1024,
		               &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 1024 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_close(
		          test_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          test_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		offset = libcfile_file_seek_offset(
		          test_file,
		          0,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_set_block_size(
		          test_file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) test_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) test_file )->descriptor );
#endif

		read_count = libcfile_file_read_buffer_with_error_code(
		              test_file,
		              read_buffer,
		              512,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) test_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) test_file )->descriptor = -1;
#endif

		result = libcfile_file_open(
		          test_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_set_block_size(
		          test_file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_set_block_size(
		          test_file,
		          0,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) test_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) test_file )->descriptor );
#endif

		/* Test a direct read without block size that fails
		 * with a closed file handle or descriptor
		 */
		read_count = libcfile_file_read_buffer_with_error_code(
		              test_file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) test_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) test_file )->descriptor = -1;
#endif

		result = libcfile_file_free(
		          &test_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "test_file",
		 test_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		with_temporary_file = 0;
	}
	else
	{
		result = libcfile_file_free(
		          &test_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "test_file",
		 test_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test block data based reads
	 */
	if( ( ( file_size % 1024 ) == 0 )
	 && ( file_size >= 2048 ) )
	{
		/* Read the first bytes with a remainder read
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          0,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 100 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              50,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 50 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              411,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 411 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read block aligned data from the block aligned offset
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          1024,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 1024 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              1024,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 1024 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test reads at the end of the file
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          (off64_t) file_size,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) file_size );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              0,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_set_block_size(
		          file,
		          1024,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test a pre-aligned and block data read
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          137,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 137 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		expected_read_count = (ssize_t) 2000;

		if( file_size < (size64_t) 2137 )
		{
			expected_read_count = (ssize_t) ( file_size - 137 );
		}
		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              2000,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 expected_read_count );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
		( (libcfile_internal_file_t *) file )->block_data_offset = 100;

		( (libcfile_internal_file_t *) file )->current_offset = 0;

#if defined( HAVE_NO_BUILTIN_MEMCPY )
		/* Test a block data copy where the memcpy fails
		 */
		cfile_test_memcpy_attempts_before_fail = 0;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              50,
		              &error_code,
		              &error );

		if( cfile_test_memcpy_attempts_before_fail != -1 )
		{
			cfile_test_memcpy_attempts_before_fail = -1;
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_NO_BUILTIN_MEMCPY ) */

		/* Test a remainder read where the memset fails
		 */
		cfile_test_memset_attempts_before_fail = 0;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              1100,
		              &error_code,
		              &error );

		if( cfile_test_memset_attempts_before_fail != -1 )
		{
			cfile_test_memset_attempts_before_fail = -1;

			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#if defined( HAVE_NO_BUILTIN_MEMCPY )
		/* Test a remainder read where the memcpy fails
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          0,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		cfile_test_memcpy_attempts_before_fail = 0;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		if( cfile_test_memcpy_attempts_before_fail != -1 )
		{
			cfile_test_memcpy_attempts_before_fail = -1;
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_NO_BUILTIN_MEMCPY ) */
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

		/* Test a pre-aligned read at the end of the file
		 * where the read of the block data fails
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          (off64_t) file_size,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) file_size );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		( (libcfile_internal_file_t *) file )->block_data_offset = 100;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
		/* Test a pre-aligned read where the memset fails
		 */
		cfile_test_memset_attempts_before_fail = 0;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		if( cfile_test_memset_attempts_before_fail != -1 )
		{
			cfile_test_memset_attempts_before_fail = -1;

			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

		/* Test an invalid file missing block data
		 */
		block_data = ( (libcfile_internal_file_t *) file )->block_data;

		( (libcfile_internal_file_t *) file )->block_data = NULL;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		( (libcfile_internal_file_t *) file )->block_data = block_data;

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		result = libcfile_file_set_block_size(
		          file,
		          1024,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test an invalid file with an out of bounds offset
		 */
		( (libcfile_internal_file_t *) file )->current_offset = (size64_t) -1;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		offset = libcfile_file_seek_offset(
		          file,
		          0,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test reading past the end of the file
		 */
		( (libcfile_internal_file_t *) file )->current_offset = (size64_t) file_size + 1;

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              100,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Test a remainder read at the end of the file
		 * where the read of the block data fails
		 */
		offset = libcfile_file_seek_offset(
		          file,
		          (off64_t) file_size - 64,
		          SEEK_SET,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) ( file_size - 64 ) );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		( (libcfile_internal_file_t *) file )->block_data_offset = 0;

#if defined( WINAPI )
#if defined( __BORLANDC__ ) && __BORLANDC__ <= 0x0520
		large_integer_offset.QuadPart = (LONGLONG) ( file_size - 64 );
#else
		large_integer_offset.LowPart  = (DWORD) ( 0x0ffffffffUL & ( file_size - 64 ) );
		large_integer_offset.HighPart = (LONG) ( ( file_size - 64 ) >> 32 );
#endif
		SetFilePointerEx(
		 ( (libcfile_internal_file_t *) file )->handle,
		 large_integer_offset,
		 NULL,
		 FILE_BEGIN );
#else
		lseek(
		 ( (libcfile_internal_file_t *) file )->descriptor,
		 (off_t) ( file_size - 64 ),
		 SEEK_SET );
#endif

		read_count = libcfile_file_read_buffer_with_error_code(
		              file,
		              read_buffer,
		              64,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* Test a block based read of the entire file
		 */
		if( file_size == 2048 )
		{
			offset = libcfile_file_seek_offset(
			          file,
			          0,
			          SEEK_SET,
			          &error );

			CFILE_TEST_ASSERT_EQUAL_INT64(
			 "offset",
			 offset,
			 (int64_t) 0 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libcfile_file_set_block_size(
			          file,
			          2048,
			          &error );

			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			read_count = libcfile_file_read_buffer_with_error_code(
			              file,
			              read_buffer,
			              2048,
			              &error_code,
			              &error );

			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 2048 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			read_count = libcfile_file_read_buffer_with_error_code(
			              file,
			              read_buffer,
			              2048,
			              &error_code,
			              &error );

			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 0 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
	}
	/* Clean up
	 */
	offset = libcfile_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_set_block_size(
	          file,
	          0,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Initialize test
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test read buffer with error code on a closed file
	 */
	read_count = libcfile_file_read_buffer_with_error_code(
	              closed_file,
	              buffer,
	              0,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
	if( test_file != NULL )
	{
		libcfile_file_free(
		 &test_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_is_open function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_is_open(
     libcfile_file_t *file )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *closed_file = NULL;
	int result                   = 0;

	/* Test regular cases
	 */
	result = libcfile_file_is_open(
	          file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_is_open(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a closed file
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_is_open(
	          closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libcfile_file_get_offset function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_get_offset(
     libcfile_file_t *file )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *closed_file = NULL;
	off64_t offset               = 0;
	int result                   = 0;

	/* Test regular cases
	 */
	result = libcfile_file_get_offset(
	          file,
	          &offset,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_get_offset(
	          NULL,
	          &offset,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_get_offset(
	          file,
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a closed file
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_get_offset(
	          closed_file,
	          &offset,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

/* Tests the libcfile_internal_file_get_size function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_internal_file_get_size(
     libcfile_file_t *file )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *bad_file            = NULL;
	libcfile_file_t *closed_file         = NULL;
	size64_t size                        = 0;
	int result                           = 0;
	int with_temporary_file              = 0;

#if defined( WINAPI )
	libcfile_file_t *device_file         = NULL;
	HANDLE device_handle                 = INVALID_HANDLE_VALUE;
	uint8_t is_device_filename           = 0;
#elif !defined( __MINGW32__ )
	libcfile_file_t *device_file         = NULL;
#endif

	/* Test regular cases
	 */
	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) file,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Test get size on a file flagged as a device filename
	 */
	is_device_filename = ( (libcfile_internal_file_t *) file )->is_device_filename;

	( (libcfile_internal_file_t *) file )->is_device_filename = 1;

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) file,
	          &size,
	          &error );

	( (libcfile_internal_file_t *) file )->is_device_filename = is_device_filename;

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test get size on a physical drive handle where GetFileSizeEx fails
	 */
	device_handle = CreateFileA(
	                 (LPCSTR) "\\\\.\\PhysicalDrive0",
	                 0,
	                 FILE_SHARE_READ | FILE_SHARE_WRITE,
	                 NULL,
	                 OPEN_EXISTING,
	                 0,
	                 NULL );

	if( device_handle != INVALID_HANDLE_VALUE )
	{
		result = libcfile_file_initialize(
		          &device_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "device_file",
		 device_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		( (libcfile_internal_file_t *) device_file )->handle = device_handle;

		result = libcfile_internal_file_get_size(
		          (libcfile_internal_file_t *) device_file,
		          &size,
		          &error );

		( (libcfile_internal_file_t *) device_file )->handle = INVALID_HANDLE_VALUE;

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		result = libcfile_file_free(
		          &device_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "device_file",
		 device_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		CloseHandle(
		 device_handle );

		device_handle = INVALID_HANDLE_VALUE;
	}

#elif !defined( __MINGW32__ )
	/* Test get size on a device file
	 */
	result = libcfile_file_initialize(
	          &device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "device_file",
	 device_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) device_file,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK )
	/* Test get size on a device file with lseek to end failing
	 */
	cfile_test_lseek_attempts_before_fail = 0;

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) device_file,
	          &size,
	          &error );

	if( cfile_test_lseek_attempts_before_fail != -1 )
	{
		cfile_test_lseek_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	/* Test get size on a device file with lseek back to offset failing
	 */
	cfile_test_lseek_attempts_before_fail = 1;

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) device_file,
	          &size,
	          &error );

	if( cfile_test_lseek_attempts_before_fail != -1 )
	{
		cfile_test_lseek_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( __GLIBC__ ) && defined( HAVE_IOCTL ) && defined( BLKGETSIZE64 )
	/* Test get size on a device file with ioctl BLKGETSIZE64 succeeding
	 */
	cfile_test_ioctl_return_data_64bit       = 4096;
	cfile_test_ioctl_return_data_size        = 8;
	cfile_test_ioctl_attempts_before_succeed = 0;

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) device_file,
	          &size,
	          &error );

	if( cfile_test_ioctl_attempts_before_succeed != -1 )
	{
		cfile_test_ioctl_attempts_before_succeed = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_EQUAL_UINT64(
		 "size",
		 size,
		 (uint64_t) 4096 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( __GLIBC__ ) && defined( HAVE_IOCTL ) && defined( BLKGETSIZE64 ) */
#endif /* defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) */

	result = libcfile_file_close(
	          device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "device_file",
	 device_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( WINAPI ) */

	/* Test error cases
	 */
	result = libcfile_internal_file_get_size(
	          NULL,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) file,
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a closed file
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) closed_file,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
	/* Test with memset failing
	 */
	cfile_test_memset_attempts_before_fail = 0;

	result = libcfile_internal_file_get_size(
	          (libcfile_internal_file_t *) file,
	          &size,
	          &error );

	if( cfile_test_memset_attempts_before_fail != -1 )
	{
		cfile_test_memset_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

	/* Test get size with a closed file handle or descriptor
	 */
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          bad_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) bad_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) bad_file )->descriptor );
#endif

		result = libcfile_internal_file_get_size(
		          (libcfile_internal_file_t *) bad_file,
		          &size,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) bad_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) bad_file )->descriptor = -1;
#endif

		result = libcfile_file_free(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && !defined( WINAPI )
	cfile_test_lseek_attempts_before_fail = -1;
#if defined( __GLIBC__ )
	cfile_test_ioctl_attempts_before_succeed = -1;
#endif
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
#if defined( WINAPI )
	if( device_file != NULL )
	{
		( (libcfile_internal_file_t *) device_file )->handle = INVALID_HANDLE_VALUE;

		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	if( device_handle != INVALID_HANDLE_VALUE )
	{
		CloseHandle(
		 device_handle );
	}
#elif !defined( __MINGW32__ )
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
#endif
	if( bad_file != NULL )
	{
		libcfile_file_free(
		 &bad_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

/* Tests the libcfile_file_get_size function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_get_size(
     libcfile_file_t *file )
{
	libcerror_error_t *error = NULL;
	size64_t size            = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libcfile_file_get_size(
	          file,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_get_size(
	          NULL,
	          &size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_get_size(
	          file,
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libcfile_file_is_device function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_is_device(
     libcfile_file_t *file )
{
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };

	libcerror_error_t *error             = NULL;
	libcfile_file_t *bad_file            = NULL;
	libcfile_file_t *closed_file         = NULL;
	int result                           = 0;
	int with_temporary_file              = 0;

#if defined( WINAPI )
	libcfile_file_t *pipe_file           = NULL;
	HANDLE read_pipe_handle              = INVALID_HANDLE_VALUE;
	HANDLE write_pipe_handle             = INVALID_HANDLE_VALUE;
	uint8_t is_device_filename           = 0;
#elif !defined( __MINGW32__ )
	libcfile_file_t *device_file         = NULL;
#endif

	/* Test regular cases
	 */
	result = libcfile_file_is_device(
	          file,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Test a disk file flagged as a device filename
	 */
	is_device_filename = ( (libcfile_internal_file_t *) file )->is_device_filename;

	( (libcfile_internal_file_t *) file )->is_device_filename = 1;

	result = libcfile_file_is_device(
	          file,
	          &error );

	( (libcfile_internal_file_t *) file )->is_device_filename = is_device_filename;

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a pipe handle (FILE_TYPE_PIPE)
	 */
	if( CreatePipe(
	     &read_pipe_handle,
	     &write_pipe_handle,
	     NULL,
	     0 ) != 0 )
	{
		result = libcfile_file_initialize(
		          &pipe_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "pipe_file",
		 pipe_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		( (libcfile_internal_file_t *) pipe_file )->handle = read_pipe_handle;

		result = libcfile_file_is_device(
		          pipe_file,
		          &error );

		( (libcfile_internal_file_t *) pipe_file )->handle = INVALID_HANDLE_VALUE;

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_free(
		          &pipe_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "pipe_file",
		 pipe_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		CloseHandle(
		 read_pipe_handle );
		CloseHandle(
		 write_pipe_handle );

		read_pipe_handle  = INVALID_HANDLE_VALUE;
		write_pipe_handle = INVALID_HANDLE_VALUE;
	}

#elif !defined( __MINGW32__ )
	result = libcfile_file_initialize(
	          &device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "device_file",
	 device_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_is_device(
	          device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_close(
	          device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &device_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "device_file",
	 device_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( WINAPI ) */

	/* Test error cases
	 */
	result = libcfile_file_is_device(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a closed file
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_is_device(
	          closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
	/* Test with memset failing
	 */
	cfile_test_memset_attempts_before_fail = 0;

	result = libcfile_file_is_device(
	          file,
	          &error );

	if( cfile_test_memset_attempts_before_fail != -1 )
	{
		cfile_test_memset_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

	/* Test is device with a closed file handle or descriptor
	 */
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          bad_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ_WRITE,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( WINAPI )
		CloseHandle(
		 ( (libcfile_internal_file_t *) bad_file )->handle );
#else
		close(
		 ( (libcfile_internal_file_t *) bad_file )->descriptor );
#endif

		result = libcfile_file_is_device(
		          bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file handle or descriptor is already closed, clear the state
		 */
#if defined( WINAPI )
		( (libcfile_internal_file_t *) bad_file )->handle = INVALID_HANDLE_VALUE;
#else
		( (libcfile_internal_file_t *) bad_file )->descriptor = -1;
#endif

		result = libcfile_file_free(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
#if defined( WINAPI )
	if( pipe_file != NULL )
	{
		( (libcfile_internal_file_t *) pipe_file )->handle = INVALID_HANDLE_VALUE;

		libcfile_file_free(
		 &pipe_file,
		 NULL );
	}
	if( read_pipe_handle != INVALID_HANDLE_VALUE )
	{
		CloseHandle(
		 read_pipe_handle );
	}
	if( write_pipe_handle != INVALID_HANDLE_VALUE )
	{
		CloseHandle(
		 write_pipe_handle );
	}
#elif !defined( __MINGW32__ )
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
#endif
	if( bad_file != NULL )
	{
		libcfile_file_free(
		 &bad_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

/* Tests the libcfile_internal_file_io_control_read_with_error_code function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_internal_file_io_control_read_with_error_code(
     libcfile_file_t *file )
{
	uint8_t control_data[ 32 ];
	uint8_t data[ 128 ];

	libcerror_error_t *error = NULL;
	ssize_t read_count       = 0;
	uint32_t error_code      = 0;
	int result               = 0;

#if defined( WINAPI )
	HANDLE file_handle       = INVALID_HANDLE_VALUE;
#else
	int file_descriptor      = -1;
#endif

	/* Initialize test
	 */
	result = libcfile_file_is_device(
	          file,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
#if defined( WINAPI )
	if( result == 0 )
	{
#if defined( FSCTL_GET_COMPRESSION )
		/* Test an IO control read that succeeds on a regular NTFS file
		 */
		read_count = libcfile_internal_file_io_control_read_with_error_code(
		              (libcfile_internal_file_t *) file,
		              (uint32_t) FSCTL_GET_COMPRESSION,
		              NULL,
		              0,
		              data,
		              2,
		              &error_code,
		              &error );

		if( read_count == -1 )
		{
			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 2 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
#endif /* defined( FSCTL_GET_COMPRESSION ) */
	}
#elif defined( HAVE_IOCTL ) && defined( FIOCLEX )
	if( result == 0 )
	{
		/* Test an IO control read that succeeds on a regular file
		 * FIOCLEX sets the close-on-exec flag
		 */
		read_count = libcfile_internal_file_io_control_read_with_error_code(
		              (libcfile_internal_file_t *) file,
		              FIOCLEX,
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 128 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( WINAPI ) */

	/* Test error cases
	 */
	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              NULL,
	              0,
	              control_data,
	              32,
	              data,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	file_handle = ( (libcfile_internal_file_t *) file )->handle;

	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
	file_descriptor = ( (libcfile_internal_file_t *) file )->descriptor;

	( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif

	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              control_data,
	              32,
	              data,
	              128,
	              &error_code,
	              &error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = file_handle;
#else
	( (libcfile_internal_file_t *) file )->descriptor = file_descriptor;
#endif

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              NULL,
	              32,
	              data,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              control_data,
	              32,
	              NULL,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              control_data,
	              32,
	              data,
	              128,
	              NULL,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if ( UINT32_MAX < SSIZE_MAX )
	/* Test invalid control data and data sizes
	 */
	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              control_data,
	              (size_t) UINT32_MAX + 1,
	              data,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              NULL,
	              0,
	              data,
	              (size_t) UINT32_MAX + 1,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#endif /* ( UINT32_MAX < SSIZE_MAX ) */

#if defined( WINAPI )
#if defined( IOCTL_DISK_GET_LENGTH_INFO )
	if( result == 0 )
	{
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_internal_file_io_control_read_with_error_code(
		              (libcfile_internal_file_t *) file,
		              (uint32_t) IOCTL_DISK_GET_LENGTH_INFO,
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( IOCTL_DISK_GET_LENGTH_INFO ) */

#elif defined( HAVE_IOCTL )
	read_count = libcfile_internal_file_io_control_read_with_error_code(
	              (libcfile_internal_file_t *) file,
	              0,
	              control_data,
	              0,
	              data,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO )
	if( result == 0 )
	{
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_internal_file_io_control_read_with_error_code(
		              (libcfile_internal_file_t *) file,
#if defined( BLKSSZGET )
		              (uint32_t) BLKSSZGET,
#elif defined( DIOCGSECTORSIZE )
		              (uint32_t) DIOCGSECTORSIZE,
#elif defined( DKIOCGETBLOCKSIZE )
		              (uint32_t) DKIOCGETBLOCKSIZE,
#elif defined( DIOCGDINFO )
		              (uint32_t) DIOCGDINFO,
#endif
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO ) */
#endif /* defined( WINAPI ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

/* Tests the libcfile_internal_file_determine_block_size function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_internal_file_determine_block_size(
     libcfile_file_t *file )
{
	libcerror_error_t *error     = NULL;
	int result                   = 0;

#if defined( WINAPI )
	libcfile_file_t *closed_file = NULL;
#endif

	/* Test regular cases
	 * On a regular file the block size cannot be determined
	 * the function returns 1 without setting a block size
	 */
	result = libcfile_internal_file_determine_block_size(
	          (libcfile_internal_file_t *) file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          0,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Test determine block size on a closed file where WINAPI query fails
	 */
	result = libcfile_file_initialize(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_internal_file_determine_block_size(
	          (libcfile_internal_file_t *) closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &closed_file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "closed_file",
	 closed_file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( WINAPI ) */

#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && defined( __GLIBC__ ) && defined( HAVE_IOCTL ) && defined( BLKSSZGET ) && !defined( WINAPI )
	/* Test determine block size with ioctl BLKSSZGET succeeding
	 */
	cfile_test_ioctl_return_data_32bit       = 512;
	cfile_test_ioctl_return_data_size        = 4;
	cfile_test_ioctl_attempts_before_succeed = 0;

	result = libcfile_internal_file_determine_block_size(
	          (libcfile_internal_file_t *) file,
	          &error );

	if( cfile_test_ioctl_attempts_before_succeed != -1 )
	{
		cfile_test_ioctl_attempts_before_succeed = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_internal_file_set_block_size(
		          (libcfile_internal_file_t *) file,
		          0,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#if defined( HAVE_CFILE_TEST_MEMORY )
	/* Test determine block size with set_block_size failing
	 */
	cfile_test_ioctl_return_data_32bit       = 512;
	cfile_test_ioctl_return_data_size        = 4;
	cfile_test_ioctl_attempts_before_succeed = 0;
	cfile_test_malloc_attempts_before_fail   = 0;

	result = libcfile_internal_file_determine_block_size(
	          (libcfile_internal_file_t *) file,
	          &error );

	if( cfile_test_ioctl_attempts_before_succeed != -1 )
	{
		cfile_test_ioctl_attempts_before_succeed = -1;
	}
	if( cfile_test_malloc_attempts_before_fail != -1 )
	{
		cfile_test_malloc_attempts_before_fail = -1;

		result = libcfile_internal_file_set_block_size(
		          (libcfile_internal_file_t *) file,
		          0,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) */
#endif /* defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && defined( __GLIBC__ ) && defined( HAVE_IOCTL ) && defined( BLKSSZGET ) && !defined( WINAPI ) */

	/* Test error cases
	 */
	result = libcfile_internal_file_determine_block_size(
	          NULL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
#if defined( HAVE_CFILE_TEST_FUNCTION_HOOK ) && defined( __GLIBC__ ) && defined( HAVE_IOCTL ) && defined( BLKSSZGET ) && !defined( WINAPI )
	cfile_test_ioctl_attempts_before_succeed = -1;
#if defined( HAVE_CFILE_TEST_MEMORY )
	cfile_test_malloc_attempts_before_fail   = -1;
#endif
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
#if defined( WINAPI )
	if( closed_file != NULL )
	{
		libcfile_file_free(
		 &closed_file,
		 NULL );
	}
#endif
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

/* Tests the libcfile_file_io_control_read function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_io_control_read(
     libcfile_file_t *file )
{
	uint8_t control_data[ 32 ];
	uint8_t data[ 128 ];

	libcerror_error_t *error = NULL;
	ssize_t read_count       = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = libcfile_file_is_device(
	          file,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Test regular cases
	 */
	if( result == 0 )
	{
#if defined( IOCTL_DISK_GET_LENGTH_INFO )
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_file_io_control_read(
		              file,
		              (uint32_t) IOCTL_DISK_GET_LENGTH_INFO,
		              NULL,
		              0,
		              data,
		              128,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
#endif /* defined( IOCTL_DISK_GET_LENGTH_INFO ) */
#if defined( FSCTL_GET_COMPRESSION )
		/* Test an IO control read that succeeds on a regular NTFS file
		 */
		read_count = libcfile_file_io_control_read(
		              file,
		              (uint32_t) FSCTL_GET_COMPRESSION,
		              NULL,
		              0,
		              data,
		              2,
		              &error );

		if( read_count == -1 )
		{
			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 2 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
#endif /* defined( FSCTL_GET_COMPRESSION ) */
	}
#elif defined( HAVE_IOCTL )
	/* Test regular cases
	 */
	if( result == 0 )
	{
#if defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO )
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_file_io_control_read(
		              file,
#if defined( BLKSSZGET )
		              (uint32_t) BLKSSZGET,
#elif defined( DIOCGSECTORSIZE )
		              (uint32_t) DIOCGSECTORSIZE,
#elif defined( DKIOCGETBLOCKSIZE )
		              (uint32_t) DKIOCGETBLOCKSIZE,
#elif defined( DIOCGDINFO )
		              (uint32_t) DIOCGDINFO,
#endif
		              NULL,
		              0,
		              data,
		              128,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
#endif /* defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO ) */
#if defined( FIOCLEX )
		/* Test an IO control read that succeeds on a regular file
		 * FIOCLEX sets the close-on-exec flag
		 */
		read_count = libcfile_file_io_control_read(
		              file,
		              FIOCLEX,
		              NULL,
		              0,
		              data,
		              128,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 128 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
#endif /* defined( FIOCLEX ) */
	}
#endif /* defined( WINAPI ) */

	/* Test error cases
	 */
	read_count = libcfile_file_io_control_read(
	              NULL,
	              0,
	              control_data,
	              32,
	              data,
	              128,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libcfile_file_io_control_read_with_error_code function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_io_control_read_with_error_code(
     libcfile_file_t *file )
{
	uint8_t control_data[ 32 ];
	uint8_t data[ 128 ];

	libcerror_error_t *error = NULL;
	ssize_t read_count       = 0;
	uint32_t error_code      = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = libcfile_file_is_device(
	          file,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	/* Test regular cases
	 */
	if( result == 0 )
	{
#if defined( IOCTL_DISK_GET_LENGTH_INFO )
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_file_io_control_read_with_error_code(
		              file,
		              (uint32_t) IOCTL_DISK_GET_LENGTH_INFO,
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
#endif /* defined( IOCTL_DISK_GET_LENGTH_INFO ) */
#if defined( FSCTL_GET_COMPRESSION )
		/* Test an IO control read that succeeds on a regular NTFS file
		 */
		read_count = libcfile_file_io_control_read_with_error_code(
		              file,
		              (uint32_t) FSCTL_GET_COMPRESSION,
		              NULL,
		              0,
		              data,
		              2,
		              &error_code,
		              &error );

		if( read_count == -1 )
		{
			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 2 );

			CFILE_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
#endif /* defined( FSCTL_GET_COMPRESSION ) */
	}
#elif defined( HAVE_IOCTL )
	/* Test regular cases
	 */
	if( result == 0 )
	{
#if defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO )
		/* Test an IO control read that fails on a regular file
		 */
		read_count = libcfile_file_io_control_read_with_error_code(
		              file,
#if defined( BLKSSZGET )
		              (uint32_t) BLKSSZGET,
#elif defined( DIOCGSECTORSIZE )
		              (uint32_t) DIOCGSECTORSIZE,
#elif defined( DKIOCGETBLOCKSIZE )
		              (uint32_t) DKIOCGETBLOCKSIZE,
#elif defined( DIOCGDINFO )
		              (uint32_t) DIOCGDINFO,
#endif
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
#endif /* defined( BLKSSZGET ) || defined( DIOCGSECTORSIZE ) || defined( DKIOCGETBLOCKSIZE ) || defined( DIOCGDINFO ) */
#if defined( FIOCLEX )
		/* Test an IO control read that succeeds on a regular file
		 * FIOCLEX sets the close-on-exec flag
		 */
		read_count = libcfile_file_io_control_read_with_error_code(
		              file,
		              FIOCLEX,
		              NULL,
		              0,
		              data,
		              128,
		              &error_code,
		              &error );

		CFILE_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 128 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
#endif /* defined( FIOCLEX ) */
	}
#endif /* defined( WINAPI ) */

	/* Test error cases
	 */
	read_count = libcfile_file_io_control_read_with_error_code(
	              NULL,
	              0,
	              control_data,
	              32,
	              data,
	              128,
	              &error_code,
	              &error );

	CFILE_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libcfile_file_set_access_behavior function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_set_access_behavior(
     libcfile_file_t *file )
{
#if defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI )
	char narrow_temporary_filename[ 18 ] = {
		'c', 'f', 'i', 'l', 'e', '_', 't', 'e', 's', 't', '_', 'X', 'X', 'X', 'X', 'X', 'X', 0 };
#endif
	libcerror_error_t *error             = NULL;
	size64_t file_size                   = 0;
	int result                           = 0;

#if defined( WINAPI )
	HANDLE file_handle                   = INVALID_HANDLE_VALUE;
#else
	int file_descriptor                  = -1;
#endif
#if defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI )
	libcfile_file_t *bad_file            = NULL;
	int with_temporary_file              = 0;
#endif

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libcfile_file_set_access_behavior(
	          file,
	          LIBCFILE_ACCESS_BEHAVIOR_NORMAL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_set_access_behavior(
	          file,
	          LIBCFILE_ACCESS_BEHAVIOR_RANDOM,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_set_access_behavior(
	          file,
	          LIBCFILE_ACCESS_BEHAVIOR_SEQUENTIAL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libcfile_file_set_access_behavior(
	          NULL,
	          LIBCFILE_ACCESS_BEHAVIOR_NORMAL,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	file_handle = ( (libcfile_internal_file_t *) file )->handle;

	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
	file_descriptor = ( (libcfile_internal_file_t *) file )->descriptor;

	( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif

	result = libcfile_file_set_access_behavior(
	          file,
	          LIBCFILE_ACCESS_BEHAVIOR_NORMAL,
	          &error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = file_handle;
#else
	( (libcfile_internal_file_t *) file )->descriptor = file_descriptor;
#endif

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_set_access_behavior(
	          file,
	          -1,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI )
	/* Test set access behavior with a closed file descriptor
	 */
	result = cfile_test_get_temporary_filename(
	          narrow_temporary_filename,
	          18,
	          &error );

	CFILE_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	with_temporary_file = result;

	if( with_temporary_file != 0 )
	{
		result = libcfile_file_initialize(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_open(
		          bad_file,
		          narrow_temporary_filename,
		          LIBCFILE_OPEN_READ,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		close(
		 ( (libcfile_internal_file_t *) bad_file )->descriptor );

		result = libcfile_file_set_access_behavior(
		          bad_file,
		          LIBCFILE_ACCESS_BEHAVIOR_NORMAL,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* The file descriptor is already closed, clear the state
		 */
		( (libcfile_internal_file_t *) bad_file )->descriptor = -1;

		result = libcfile_file_free(
		          &bad_file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "bad_file",
		 bad_file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_remove(
		          narrow_temporary_filename,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
#if defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI )
	if( bad_file != NULL )
	{
		libcfile_file_free(
		 &bad_file,
		 NULL );
	}
	if( with_temporary_file != 0 )
	{
		libcfile_file_remove(
		 narrow_temporary_filename,
		 NULL );
	}
#endif /* defined( HAVE_POSIX_FADVISE ) && !defined( WINAPI ) */

	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

/* Tests the libcfile_internal_file_set_block_size function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_internal_file_set_block_size(
     libcfile_file_t *file )
{
	libcerror_error_t *error = NULL;
	size64_t file_size       = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          512,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test setting the same block size
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          512,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test changing the block size directly
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          1024,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          0,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
#if defined( __FreeBSD__ ) || defined( __NetBSD__ ) || defined( __OpenBSD__ )
	/* Test non-power-of-2 block size where posix_memalign fails
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          3,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#endif /* defined( __FreeBSD__ ) || defined( __NetBSD__ ) || defined( __OpenBSD__ ) */
	result = libcfile_internal_file_set_block_size(
	          NULL,
	          512,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          (size_t) SSIZE_MAX + 1,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_CFILE_TEST_MEMORY )

	/* Test libcfile_file_initialize with malloc failing
	 */
	cfile_test_malloc_attempts_before_fail = 0;

	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          512,
	          &error );

	if( cfile_test_malloc_attempts_before_fail != -1 )
	{
		cfile_test_malloc_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( OPTIMIZATION_DISABLED )

	/* Test libcfile_file_initialize with memset failing
	 */
	cfile_test_memset_attempts_before_fail = 0;

	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          512,
	          &error );

	if( cfile_test_memset_attempts_before_fail != -1 )
	{
		cfile_test_memset_attempts_before_fail = -1;
	}
	else
	{
		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( OPTIMIZATION_DISABLED ) */
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libcfile_internal_file_set_block_size(
	          (libcfile_internal_file_t *) file,
	          0,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

/* Tests the libcfile_file_set_block_size function
 * Returns 1 if successful or 0 if not
 */
int cfile_test_file_set_block_size(
     libcfile_file_t *file )
{
	libcerror_error_t *error = NULL;
	size64_t file_size       = 0;
	int access_flags         = 0;
	int result               = 0;

#if defined( WINAPI )
	HANDLE file_handle       = INVALID_HANDLE_VALUE;
#else
	int file_descriptor      = -1;
#endif

	/* Initialize test
	 */
	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	if( ( file_size % 512 ) == 0 )
	{
		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Clean up
		 */
		result = libcfile_file_set_block_size(
		          file,
		          0,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test error cases
	 */
	result = libcfile_file_set_block_size(
	          NULL,
	          512,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( WINAPI )
	file_handle = ( (libcfile_internal_file_t *) file )->handle;

	( (libcfile_internal_file_t *) file )->handle = INVALID_HANDLE_VALUE;
#else
	file_descriptor = ( (libcfile_internal_file_t *) file )->descriptor;

	( (libcfile_internal_file_t *) file )->descriptor = -1;
#endif

	result = libcfile_file_set_block_size(
	          file,
	          512,
	          &error );

#if defined( WINAPI )
	( (libcfile_internal_file_t *) file )->handle = file_handle;
#else
	( (libcfile_internal_file_t *) file )->descriptor = file_descriptor;
#endif

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libcfile_file_set_block_size(
	          file,
	          (size_t) SSIZE_MAX + 1,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	if( ( file_size % 511 ) == 0 )
	{
		result = libcfile_file_set_block_size(
		          NULL,
		          511,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	/* Test setting a block size with write access
	 */
	access_flags = ( (libcfile_internal_file_t *) file )->access_flags;

	( (libcfile_internal_file_t *) file )->access_flags = access_flags | LIBCFILE_ACCESS_FLAG_WRITE;

	result = libcfile_file_set_block_size(
	          file,
	          512,
	          &error );

	( (libcfile_internal_file_t *) file )->access_flags = access_flags;

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	if( ( file_size % 33 ) != 0 )
	{
		/* Test setting a block size that does not divide the file size
		 */
		result = libcfile_file_set_block_size(
		          file,
		          33,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( HAVE_CFILE_TEST_MEMORY )
	if( ( file_size % 512 ) == 0 )
	{
		/* Test with malloc failing
		 */
		cfile_test_malloc_attempts_before_fail = 0;

		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		if( cfile_test_malloc_attempts_before_fail != -1 )
		{
			cfile_test_malloc_attempts_before_fail = -1;
		}
		else
		{
			CFILE_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			CFILE_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_CFILE_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libcfile_file_set_block_size(
	          file,
	          0,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc,
     wchar_t * const argv[] )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
	libcerror_error_t *error   = NULL;
	libcfile_file_t *file      = NULL;
	system_character_t *source = NULL;
	system_integer_t option    = 0;
	size64_t file_size         = 0;
	int result                 = 0;

	while( ( option = cfile_test_getopt(
	                   argc,
	                   argv,
	                   _SYSTEM_STRING( "" ) ) ) != (system_integer_t) -1 )
	{
		switch( option )
		{
			case (system_integer_t) '?':
			default:
				fprintf(
				 stderr,
				 "Invalid argument: %" PRIs_SYSTEM ".\n",
				 argv[ optind - 1 ] );

				return( EXIT_FAILURE );
		}
	}
	if( optind < argc )
	{
		source = argv[ optind ];
	}
#if defined( HAVE_DEBUG_OUTPUT ) && defined( CFILE_TEST_FILE_VERBOSE )
	libcfile_notify_set_verbose(
	 1 );
	libcfile_notify_set_stream(
	 stderr,
	 NULL );
#endif
	if( source != NULL )
	{
		/* Make sure the file can be read, on some operating systems
		 * "test -r source" will pass, but open fail.
		 */
		result = libcfile_file_initialize(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NOT_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libcfile_file_open_wide(
		          file,
		          source,
		          LIBCFILE_OPEN_READ,
		          NULL );
#else
		result = libcfile_file_open(
		          file,
		          source,
		          LIBCFILE_OPEN_READ,
		          NULL );
#endif
		if( result != 1 )
		{
			source = NULL;
		}
		result = libcfile_file_close(
		          file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcfile_file_free(
		          &file,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( source == NULL )
		{
			return( 77 );
		}
	}
	CFILE_TEST_RUN(
	 "libcfile_file_initialize",
	 cfile_test_file_initialize );

	CFILE_TEST_RUN(
	 "libcfile_file_free",
	 cfile_test_file_free );

	CFILE_TEST_RUN(
	 "libcfile_file_write_buffer",
	 cfile_test_file_write_buffer );

	CFILE_TEST_RUN(
	 "libcfile_file_write_buffer_with_error_code",
	 cfile_test_file_write_buffer_with_error_code );

	CFILE_TEST_RUN(
	 "libcfile_file_resize",
	 cfile_test_file_resize );

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_open",
	 cfile_test_file_open,
	 source );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_open_with_error_code",
	 cfile_test_file_open_with_error_code,
	 source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_open_wide",
	 cfile_test_file_open_wide,
	 source );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_open_wide_with_error_code",
	 cfile_test_file_open_wide_with_error_code,
	 source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

	CFILE_TEST_RUN(
	 "libcfile_file_close",
	 cfile_test_file_close );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_open_close",
	 cfile_test_file_open_close,
	 source );

	/* Initialize test
	 */
	result = cfile_test_file_open_source(
	          &file,
	          source,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_get_size(
	          file,
	          &file_size,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( ( file_size % 512 ) == 0 )
	{
		/* Test with block size if possible
		 */
		result = libcfile_file_set_block_size(
		          file,
		          512,
		          &error );

		CFILE_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		CFILE_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_seek_offset",
	 cfile_test_file_seek_offset,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_read_buffer",
	 cfile_test_file_read_buffer,
	 file );

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) && defined( WINAPI )

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_internal_file_read_buffer_at_offset_with_error_code",
	 cfile_test_internal_file_read_buffer_at_offset_with_error_code,
	 file );

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) && defined( WINAPI ) */

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_read_buffer_with_error_code",
	 cfile_test_file_read_buffer_with_error_code,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_is_open",
	 cfile_test_file_is_open,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_get_offset",
	 cfile_test_file_get_offset,
	 file );

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_internal_file_get_size",
	 cfile_test_internal_file_get_size,
	 file );

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_get_size",
	 cfile_test_file_get_size,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_is_device",
	 cfile_test_file_is_device,
	 file );

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_internal_file_io_control_read_with_error_code",
	 cfile_test_internal_file_io_control_read_with_error_code,
	 file );

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_io_control_read",
	 cfile_test_file_io_control_read,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_io_control_read_with_error_code",
	 cfile_test_file_io_control_read_with_error_code,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_set_access_behavior",
	 cfile_test_file_set_access_behavior,
	 file );

#if defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT )

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_internal_file_determine_block_size",
	 cfile_test_internal_file_determine_block_size,
	 file );

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_internal_file_set_block_size",
	 cfile_test_internal_file_set_block_size,
	 file );

#endif /* defined( __GNUC__ ) && !defined( LIBCFILE_DLL_IMPORT ) */

	CFILE_TEST_RUN_WITH_ARGS(
	 "libcfile_file_set_block_size",
	 cfile_test_file_set_block_size,
	 file );

	/* Clean up
	 */
	result = cfile_test_file_close_source(
	          &file,
	          &error );

	CFILE_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	CFILE_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	CFILE_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		cfile_test_file_close_source(
		 &file,
		 NULL );
	}
	return( EXIT_FAILURE );
}

