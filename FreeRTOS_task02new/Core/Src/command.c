#include "command.h"
#include "string.h"
#include "CRC8_CRC16.h"
uint8_t Read_Indef=0;
uint8_t Write_Indef=0;
uint8_t buffer[COMMAND_MAX_LENGTH];

uint8_t command_AddReadIndef(uint8_t length){
    Read_Indef+=length;
    Read_Indef %= COMMAND_MAX_LENGTH;
    return Read_Indef;
}

uint8_t command_Read(uint8_t i){
    uint8_t index=i%COMMAND_MAX_LENGTH;
    return buffer[index];
}

uint8_t command_Getlength(void){
    return((Write_Indef+COMMAND_MAX_LENGTH-Read_Indef)%COMMAND_MAX_LENGTH);
}

uint8_t command_GetRemain(void){
    return(COMMAND_MAX_LENGTH-command_Getlength());
}

uint8_t command_Write(uint8_t*data,uint8_t length){
    if(command_GetRemain()<length){
        return 0;
    }
    if(Write_Indef+length<=COMMAND_MAX_LENGTH){
        memcpy(buffer+Write_Indef,data,length);
        Write_Indef+=length;
    }else{
        uint8_t first_length=COMMAND_MAX_LENGTH-Write_Indef;
        memcpy(buffer+Write_Indef,data,first_length);
        memcpy(buffer,data+first_length,length-first_length);
        Write_Indef=length-first_length;
    }
    return length;
}

uint8_t command_Get(uint8_t*command){
    while(1){
        if(command_Getlength()<COMMAND_MIN_LENGTH){
            return 0;
        }
        if(buffer[Read_Indef]!=0xAA){
            Read_Indef=command_AddReadIndef(1);
            continue;
        }
        if(command_Read(Read_Indef+1)!=0x55||command_Read(Read_Indef+2)!=0x01||command_Read(Read_Indef+3)!=0x0C
            ||command_Read(Read_Indef+COMMAND_MIN_LENGTH-2)!=0x0D||command_Read(Read_Indef+COMMAND_MIN_LENGTH-1)!=0x0A){
            Read_Indef=command_AddReadIndef(1);
            continue;
        }
        for(uint8_t i=0;i<COMMAND_MIN_LENGTH;i++){
            command[i]=command_Read(i+Read_Indef);
        }
        //Read_Indef=command_AddReadIndef(COMMAND_MIN_LENGTH);
        if(!verify_CRC16_check_sum(command, 18)){
            memset(command,0,COMMAND_MIN_LENGTH);
            Read_Indef=command_AddReadIndef(1);
            continue;
        }
        Read_Indef=command_AddReadIndef(COMMAND_MIN_LENGTH);
        return COMMAND_MIN_LENGTH;
    }
}
