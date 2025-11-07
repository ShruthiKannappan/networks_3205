# sw_sender.py - The sender in the reliable data transfer protocol 
import sys
from SW.packet_generator import packet_gen
from SW.timer import Timer

# Shared resources across threads
class sw_sender:

    def __init__(self,filename,PACKET_SIZE,TIMEOUT_INTERVAL):
        import _thread
        from SW.packet_generator import packet_gen
        from SW.timer import Timer
        self.TIMEOUT_INTERVAL = TIMEOUT_INTERVAL
        self.base = 0
        self.mutex = _thread.allocate_lock()
        self.send_timer = Timer(self.TIMEOUT_INTERVAL)
        self.PACKET_SIZE = PACKET_SIZE
        self.RECEIVER_ADDR = ('localhost', 8080)
        self.SENDER_ADDR = ('localhost', 0)
        self.SLEEP_INTERVAL = 0.05
        self.WINDOW_SIZE = 1
        self.filename = filename


# Sets the window size
    def set_WINDOW_SIZE(self,num_packets):
        return min(self.WINDOW_SIZE, num_packets - self.base)

# Send thread
    def send_gbn(self,sock, filename):
        import SW.packet as packet
        import _thread
        import time
        from SW.packet_generator import packet_gen
        packet_generator = packet_gen(self.filename,self.PACKET_SIZE)
        packets = packet_generator.generate_packets()
        num_packets = len(packets)
        print('I gots', num_packets)
        self.WINDOW_SIZE = self.set_WINDOW_SIZE(num_packets)
        next_to_send = 0
        self.base = 0

        # Start the receiver thread
        _thread.start_new_thread(self.receive, (sock,))

        while self.base < num_packets:
            self.mutex.acquire()
            # Send all the packets in the window
            while next_to_send < self.base + self.WINDOW_SIZE:
                print('Sending packet', next_to_send)
                self.send(packets[next_to_send], sock, self.RECEIVER_ADDR)
                next_to_send += 1

        # Start the timer
            if not self.send_timer.running():
                print('Starting timer')
                self.send_timer.start()

        # Wait until a timer goes off or we get an ACK
            while self.send_timer.running() and not self.send_timer.timeout():
                self.mutex.release()
                print('Sleeping')
                time.sleep(self.SLEEP_INTERVAL)
                self.mutex.acquire()

            if self.send_timer.timeout():
                # Looks like we timed out
                print('Timeout')
                self.send_timer.stop();
                next_to_send = self.base
            else:
                print('Shifting window')
                self.WINDOW_SIZE = self.set_WINDOW_SIZE(num_packets)
            self.mutex.release()

    # Send empty packet as sentinel
        self.send(packet.make_empty(), sock, self.RECEIVER_ADDR)
       
    
# Receive thread
    def receive(self,sock):
        import SW.packet as packet
        while True:
            pkt, _ = self.recv(sock);
            ack, _ = packet.extract(pkt);

            # If we get an ACK for the first in-flight packet
            print('Got ACK', ack)
            if (ack >= self.base):
                self.mutex.acquire()
                self.base = ack + 1
                print('base updated', self.base)
                self.send_timer.stop()
                self.mutex.release()
                
    
    def gbn_run(self):
        import socket
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.bind(self.SENDER_ADDR)
        self.send_gbn(sock, self.filename)
        sock.close()
        
    def send(self,packet, sock, addr):
        sock.sendto(packet, addr)
    
    def recv(self,sock):
        packet, addr = sock.recvfrom(self.PACKET_SIZE*2)
        return packet, addr
    
    
# Main function
if __name__ == '__main__':
    if len(sys.argv) != 2:
        print('Expected filename as command line argument')
        exit()
    filename = sys.argv[1]
    packet_size = sys.argv[2]
    window_size = sys.argv[3]
    gbn = sw_sender(filename,packet_size,window_size,0.5)
    
    gbn.run_gbn()
