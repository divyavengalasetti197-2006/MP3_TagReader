#include<stdio.h>
#include<string.h>
#include<stdlib.h>
struct frame
{
	char id[5];
	unsigned char size[4];
	unsigned char flags[2];
};
unsigned int get_frame_size(unsigned char size[4])
{
	unsigned int value;

	value=((unsigned int)size[0]<<24)|
		((unsigned int)size[1]<<16)|
		((unsigned int)size[2]<<8)|
		(unsigned int)size[3];
	return value;
}
void copy_file(FILE *src,FILE *dest)
{
	unsigned char buffer[4096];
	size_t bytes;

	while((bytes=fread(buffer,1,sizeof(buffer),src))>0)
	{
		fwrite(buffer,1,bytes,dest);
	}
}

int main(int argc, char *argv[])
{
	FILE *fp;
	unsigned char buffer[128];
	unsigned char header[10];
	unsigned int tag_size;

	char title[31];
	char artist[31];
	char album[31];
	char year[5];
	char comment[31];
	
	if(argc==2 && strcmp(argv[1],"-h")==0)
	{
		printf("\n---------------MP3 TAG HEADER----------------\n");
		printf("\n-h : HELP");
		printf("\n-v : View MP3 tag information");
		printf("\n-e : Edit MP3 tag information");
		printf("\n\n---------------------------------------------\n");
		return 0;
	}


	if(argc==3 && strcmp(argv[1],"-v")==0)
	{
		printf("argc : %d\n",argc);
		printf("argv[0] :%s\n",argv[0]);
		printf("argv[1] :%s\n",argv[1]);
		printf("argv[2] :%s\n",argv[2]);

	fp=fopen(argv[2],"rb");
	if(fp==NULL)
	{
		perror("fopen");
		return 1;
	}
	if(fseek(fp,-128,SEEK_END)!=0)
	{
		printf("Unable to seek files\n");
		fclose(fp);
		return 1;
	}

	if(fread(buffer,1,128,fp)!=128)
	{
		printf("Unable to read ID3v1 tag\n");
		fclose(fp);
		return 1;
	}

	if(strncmp(buffer,"TAG",3)==0)
	{
		printf("ID3v1 tag found\n");

		strncpy(title,buffer+3,30);
		title[30]='\0';

		strncpy(artist,buffer+33,30);
		artist[30]='\0';

		strncpy(album,buffer+63,30);
		album[30]='\0';

		strncpy(year,buffer+93,4);
		year[4]='\0';

		strncpy(comment,buffer+97,30);
		comment[30]='\0';

		printf("\n-------------------------MP3 TAG INFORMATION-----------------------\n");

		printf("Title	: %s\n",title);
		printf("Artist	: %s\n",artist);
		printf("Album	: %s\n",album);
		printf("Year	: %s\n",year);
		printf("Comment	: %s\n",comment);
		printf("Genre	: %u\n",(unsigned char)buffer[127]);

		printf("---------------------------------------------------------------------\n");
	}
	else
	{
		printf("ID3v1 tag not found\n");
	}

	/*check ID3v2 tag*/
	fseek(fp,0,SEEK_SET);
	if(fread(header,1,10,fp)!=10)
	{
		printf("Unable to read ID3v2 header\n");
		fclose(fp);
		return 1;
	}
	if(header[0]=='I' && header[1]=='D' && header[2]=='3')
	{
		printf("\nID3v2 tag found\n");

		printf("Version		: %d\n",header[3]);
		printf("Revision	: %d\n",header[4]);
		printf("Flags		: 0x%02X\n",header[5]);

		tag_size=((header[6]&0x7F)<<21)|                     /*7F represent 127*/
			((header[7]&0x7F)<<14)|
			((header[8]&0x7F)<<7)|
			(header[9]&0x7F);
		printf("Tag Size : %u bytes\n",tag_size);
		if(header[3]==2)
		{
			printf("ID3v2.2\n");
		}
		else if(header[3]==3)
		{
			struct frame frame;
			printf("ID3v2.3\n");
			unsigned int frame_size;
			unsigned int bytes_read=0;
			unsigned char data[1024];

			char title[100]= "";
			char artist[100]= "";
			char album[100]= "";
			char year[100]= "";
			char genre[100]= "";
			char comment[100]= "";

			while(bytes_read<tag_size)
			{

			/*Read Frame ID*/
			if(fread(frame.id,1,4,fp)!=4)
			{
				printf("Unable to read from ID\n");
				break;
			}
			frame.id[4]='\0';

			/*check for empty frame*/
			if(frame.id[0]=='\0')
			{
				break;
			}

			/*Read Frame Size*/
			if(fread(frame.size,1,4,fp)!=4)
			{
				printf("Unable to read frame size\n");
				break;
			}

			/*Read Frame Flags*/
			if(fread(frame.flags,1,2,fp)!=2)
			{
				printf("Unable to read frame flags\n");
				break;
			}
			frame_size=get_frame_size(frame.size);
			if(frame_size>sizeof(data))
			{
				printf("Frame is too large\n");
				fclose(fp);
				return 1;
			}
			if(fread(data,1,frame_size,fp)!=frame_size)
			{
				printf("Unable to read frame data\n");
				fclose(fp);
				return 1;
			}
			if(frame_size>1)
			{
				if(strcmp(frame.id,"TIT2")==0)
				{
					strncpy(title,(char *)&data[1],sizeof(title)-1);
					title[sizeof(title)-1]='\0';
				}
				else if(strcmp(frame.id,"TPE1")==0)
				{
					strncpy(artist,(char *)&data[1],sizeof(artist)-1);
					artist[sizeof(artist)-1]='\0';
				}
				else if(strcmp(frame.id,"TALB")==0)
				{
					strncpy(album,(char *)&data[1],sizeof(album)-1);
					album[sizeof(album)-1]='\0';
				}
				else if(strcmp(frame.id,"TYER")==0)
				{
					strncpy(year,(char *)&data[1],sizeof(year)-1);
					year[sizeof(year)-1]='\0';
				}
				else if(strcmp(frame.id,"TCON")==0)
				{
					strncpy(genre,(char *)&data[1],sizeof(genre)-1);
					genre[sizeof(genre)-1]='\0';
				}
				else if(strcmp(frame.id,"COMM")==0)
				{
					if(frame_size>4)
					{
						strncpy(comment,(char *)&data[4],sizeof(comment)-1);
						comment[sizeof(comment)-1]='\0';
					}
				}
			}

			/*printf("Frame Data :");
			for(unsigned int i=0;i<frame_size;i++)
			{
				printf("%02X",data[i]);
			}*/
			printf("\n");

			printf("\nFrame\n");
			printf("Frame ID : %s\n",frame.id);
			printf("Size bytes : %02X %02X %02X %02X\n",
					frame.size[0],
					frame.size[1],
					frame.size[2],
					frame.size[3]);
			printf("Frame Size : %u bytes\n",frame_size);
			printf("Flags : %02X %02X\n",
					frame.flags[0],
					frame.flags[1]);
			/*Skip frame data for now*/
			bytes_read=bytes_read+10+frame_size;
			}
			printf("\n");
			printf("---------------------MP3 TAG INFORMATION---------------------\n");

			printf("Title	: %s\n",title);
			printf("Artist	: %s\n",artist);
			printf("Album	: %s\n",album);
			printf("Year	: %s\n",year);
			printf("Genre	: %s\n",genre);
			printf("Comment	: %s\n",comment);

			printf("------------------------------------------------------------\n");

		}
		else if(header[3]==4)
		{
			printf("ID3v2.4 - Not supported\n");
		}
		else
		{
			printf("Unknown ID3v2 version\n");
		}
	}
	else
	{
		printf("ID3v2 tag not found\n");
	}
	fclose(fp);
	return 0;
	}

	if(argc==5 && strcmp(argv[1],"-e")==0)
	{
		char frame_id[5];

		FILE *src;
		FILE *dest;
		long frame_pos;
		unsigned int frame_size;
		unsigned char header[10];
		unsigned char copy_buffer[4096];
		size_t bytes;
		long remaining;

		printf("Edit operation\n");
		printf("File	: %s\n",argv[2]);
		printf("Option	: %s\n",argv[3]);
		printf("Value	: %s\n",argv[4]);
		/*Convert option to frame*/
		if(strcmp(argv[3],"-t")==0)
		{
			strcpy(frame_id,"TIT2");
		}
		else if(strcmp(argv[3],"-a")==0)
		{
			strcpy(frame_id,"TPE1");
		}
		else if(strcmp(argv[3],"-A")==0)
		{
			strcpy(frame_id,"TALB");
		}
		else if(strcmp(argv[3],"-y")==0)
		{
			strcpy(frame_id,"TYER");
		}
		else if(strcmp(argv[3],"-c")==0)
		{
			strcpy(frame_id,"COMM");
		}
		else
		{
			printf("Invalid edit option\n");
			return 1;
		}

		printf("Frame ID : %s\n",frame_id);

		/*Open file*/

		src=fopen(argv[2],"rb");

		if(src==NULL)
		{
			perror("fopen");
			return 1;
		}

		/*READ ID3v2 HEADER*/

		if(fread(header,1,10,src)!=10)
		{
			printf("Unable to read ID#v2 header\n");
			fclose(src);
			return 1;
		}

		/*CHECK ID3*/
		if(strncmp((char *)header,"ID3",3)!=0)
		{
			printf("ID3v2 tag not found\n");
				fclose(src);
			return 1;
		}

		/*CHECK VERSION*/
		if(header[3]!=3)
		{
			printf("Only ID3v2.3 is supported for editing\n");
			fclose(src);
			return 1;
		}
		printf("ID3v2.3 tag found\n");

		/*SEARCH FRAME*/
		while(1)
		{
			char id[5];
			unsigned char size_bytes[4];
			unsigned char flags[2];
			unsigned int size;

			if(fread(id,1,4,src)!=4)
			{
				printf("Requested frame not found!\n");
				fclose(src);
				return 1;
			}
			id[4]='\0';

			if(fread(size_bytes,1,4,src)!=4)
			{
				printf("Unable to read frame size\n");
				fclose(src);
				return 1;
			}
			if(fread(flags,1,2,src)!=2)
			{
				printf("Unable to read frame flags\n");
				fclose(src);
				return 1;
			}
			size=((unsigned int)size_bytes[0]<<24)|
				((unsigned int)size_bytes[1]<<16)|
				((unsigned int)size_bytes[2]<<8)|
				(unsigned int)size_bytes[3];
			printf("Checking frame : %s\n",id);
			if(strcmp(id,frame_id)==0)
			{
				frame_pos=ftell(src);
				frame_size=size;
				printf("Requested frame found	: %s\n",id);
				printf("Current frame size	: %u bytes\n",frame_size);
				printf("Frame data position : %ld\n",frame_pos);
				break;
			}

						if(fseek(src,size,SEEK_CUR)!=0)
						{
							printf("Unable to skip frame\n");
								fclose(src);
							return 1;
						}
		}
		/*Create duplicate file*/
		dest=fopen("temp.mp3","wb");
		if(dest==NULL)
		{
			perror("temp.mp3");
			fclose(src);
			return 1;
		}

		/*go back to beginning of the file */
		rewind(src);

		/*copy everything before frame data*/
		remaining=frame_pos;
		while(remaining>0)
		{
			size_t to_read;
			to_read=remaining<sizeof(copy_buffer)?remaining:sizeof(copy_buffer);
			bytes=fread(copy_buffer,1,to_read,src);
			if(bytes==0)
			{
				printf("Error while copying files\n");
				fclose(src);
				fclose(dest);
				return 1;
			}
			fwrite(copy_buffer,1,bytes,dest);
			remaining=remaining-bytes;
		}
		fputc(0,dest);
		/*write new value*/
		unsigned int new_line;
		new_line=strlen(argv[4]);
		if(new_line+1>frame_size)
		{
			printf("\nNew value is too long!\n");
			printf("Maximum characters allowed : %u\n",frame_size-1);
			fclose(src);
			fclose(dest);
			remove("temp.mp3");
			return 1;
		}
		fwrite(argv[4],1,new_line,dest);

		/*fill remaining space with zero*/

		for(unsigned int i=new_line+1;
			i<frame_size;
			i++)
		{
			fputc(0,dest);
		}
		/*skip old frame data*/
		if(fseek(src,frame_size,SEEK_CUR)!=0)
		{
			printf("Unable to skip old frame data\n");
			fclose(src);
			fclose(dest);
			return 1;
		}
		while((bytes=fread(copy_buffer,1,sizeof(copy_buffer),src))>0)
		{
			fwrite(copy_buffer,1,bytes,dest);
		}
		fclose(src);
		fclose(dest);
		printf("\n---------------------------------------------------------------\n");
		printf("Editing Completed succesfully\n");
		printf("Output file :temp.mp3\n");
		printf("-----------------------------------------------------------------\n");
		return 0;
	}		
	/*Invalid Option*/
	printf("Usage:\n");
	printf("./a.out -h\n");
	printf("./a.out -v <mp3_file>\n");
	printf("./a.out -e <mp3_file> <option> <value>\n");
	return 1;
}

