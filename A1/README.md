## PCAP and HAR Analysis
* This folder contains pcap_analysis.ipynb , har_analysis.ipynb , dns.ipynb and README.ipynb
* To run the code, keep the pcap and har files in the same directory as the .ipynb file.


## Files
* All .pcap and .har files used are [here](https://drive.google.com/drive/folders/15GM1F35wCjQfrtdCyWL6pvCKnO_JyOxq?usp=sharing).

## Approach

### Act 1
<font size="5"> __A :__ </font>
* Packets are filtered based on src and dst of MAC address.
* Mac address are extracted based on source of first dns query made in both Subpart A and B
* __To use custom mac_adress__ , go to function ```extract_mac(filename)``` and uncomment ```# return '74:40:bb:67:1a:ed'``` by changing to appropriate address.
* Plot values are found by summing up the values of packets having timestamp within a 100ms slot, this slot is mapped with this value. 

<br>

<font size="5"> __B :__ </font>
* For first part, all queries pertaining to domain name are grouped based on ID and time differences of latest response and first query for each ID are calculated and the mean is reported.
* TTFB is calculated as the time elapsed from first DNS query to TLS handshake "Server Hello".
* Cumulative load percentage graph plotted in a similar fashion as part A. 

<br>

### Act 2
* Used the time_to_first_byte and page_load_time attribute of HarPage class in haralyzer.
* Used the get_requests attribute of HarPage class in haralyzer to get the list of all get request HarEntry(s) (Har Entry is a request/response entry in a Har file).
* Created a dictionary of the mimetypes of all entries. Accessed the mimetype by the mimeType attribute of HarEntry.response
* Created a list of all image, javascript, html and css mimetypes observed in part3. Created a variable to count each type and printed the results.
* Used the content size attribute of HarEntry.response , to get the asset size of a response. Created an additional images list to take all the image asset size.

<br>

### Act 3
* Domain name is extracted based on length-labels encoding format in the Question Section.
* The following flag checks are asserted :
    * Opcode , Z , RCODE (if it is a response)
    * QDCOUNT , ANCOUNT 
    * QTYPE = A (1), QCLASS = IN (1)
    * AA, NSCOUNT - No restrictions as per authoritative name servers taken, so commented out.
    * __For responses (Answer Section) :__ TYPE , CLASS , NAME ('C00C')
* IPv4 Address is decoded from RDATA field 


## Acknowledgements
* [Learn Wireshark](http://www.youtube.com/watch?feature=player_embedded&v=qxBKHsMhWKU).
* [GPT](https://chat.openai.com/) for syntax and documentation of mathplotlib, pyshark, numpy, nest_asyncio, markdown and haralyzer
* [Mockapetris](https://drive.google.com/file/d/1InnHrYKCEkxQxdzhqIteiNc4VJbQz5O1/view?usp=drive_link) for DNS documentation.

## Authors 
* **Kumaresan** (CS21B045)
* **Shruthi**   (CS21B077)