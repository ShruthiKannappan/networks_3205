# sw_receiver.py - The receiver in the reliable data transer protocol
class sw_receiver:
    def __init__(self,PACKET_SIZE,OUTPUT_FILE):
        import socket
        import sys
        import time
        from SW.packet_generator import packet_gen
        self.RECEIVER_ADDR = ('localhost', 8080)
        self.PACKET_SIZE = PACKET_SIZE
        self.packet_generator = packet_gen(None,PACKET_SIZE)
        self.OUTPUTFILE = OUTPUT_FILE

    def recv(self,sock):
        import socket
        import sys
        import time
        from SW.packet_generator import packet_gen
        packet, addr = sock.recvfrom(int(self.PACKET_SIZE*2))
        return packet, addr
    
    def send(self,packet, sock, addr):
        import socket
        import sys
        import time
        from SW.packet_generator import packet_gen
        sock.sendto(packet, addr)
    
    
    # Receive packets from the sender
    def receive(self,sock):
        # Open the file for writing
        import socket
        import sys
        import time
        from SW.packet_generator import packet_gen
        try:
            file = open(self.OUTPUTFILE, 'wb')
        except IOError:
            print('Unable to open', self.OUTPUTFILE)
            return

        expected_num = 0
        start_time = None
        while True:
            # Get the next packet from the sender
            pkt, addr = self.recv(sock)
            if(start_time==None): 
                start_time = time.time()
            if not pkt:
                break
            seq_num, data = self.packet_generator.extract(pkt)
            print('Got packet', seq_num)

            # Send back an ACK
            if seq_num == expected_num:
                print('Got expected packet')
                print('Sending ACK', expected_num)
                pkt = self.packet_generator.make(expected_num)
                self.send(pkt, sock, addr)
                expected_num += 1
                file.write(data)
            else:
                print('Sending ACK', expected_num - 1)
                pkt = self.packet_generator.make(expected_num - 1)
                self.send(pkt, sock, addr)

        end_time = time.time()
        download_time = end_time - start_time
        file.close()
        return download_time

# Main function
    def gbn_run(self):
        import socket
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.bind(self.RECEIVER_ADDR) 
        download_time = self.receive(sock)
        sock.close()
        return download_time
        
if __name__ == '__main__':
    import socket
    import sys
    import time
    from SW.packet_generator import packet_gen
    if len(sys.argv) != 3:
        print('Expected input_filename and packet_size download_time output file as command line argument')
        exit()
    input_filename = sys.argv[1]
    packet_size = int(sys.argv[2])
    # output_filename = sys.argv[3]
    gbn_receiver_obj = sw_receiver(packet_size*1024,input_filename)
    download_time = gbn_receiver_obj.gbn_run()
    with open('download_time_gbn.txt', 'a') as f:
        f.write(str(download_time)+"\n")

