# sender.py - The sender in the reliable data transfer protocol
import packet
import socket
import sys
import _thread
import time

from packet_generator import packet_gen
from timer import Timer

from Source_Codes.SW.sw_sender import sw_sender

if __name__ == '__main__':
    filename = sys.argv[1]
    packet_size = int(sys.argv[2])
    window_size = float(sys.argv[3])
    rto = float(sys.argv[4])
    
    
    gbn_sender_obj = sw_sender(filename,packet_size,window_size,rto)
    download_time = gbn_sender_obj.gbn_run()

    
    # sw_sender_obj = gbn_sender(filename,packet_size,1,rto)
    # download_time = sw_sender_obj.gbn_run()
    # with open('download_time_sw.txt', 'a') as f2:
    #     f2.write(str(download_time)+"\n")
    
    
        