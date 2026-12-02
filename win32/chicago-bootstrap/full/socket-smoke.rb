require 'socket'

resolved = Addrinfo.getaddrinfo('127.0.0.1', '80', Socket::AF_INET, Socket::SOCK_STREAM)
raise 'IPv4 address lookup failed' unless resolved.any? { |addr| addr.ip_address == '127.0.0.1' && addr.ip_port == 80 }
begin
  Addrinfo.getaddrinfo('not-an-address', '80', Socket::AF_INET, Socket::SOCK_STREAM, 0, Socket::AI_NUMERICHOST)
  raise 'AI_NUMERICHOST accepted a hostname'
rescue Socket::ResolutionError
end

TCPServer.open('127.0.0.1', 0) do |server|
  TCPSocket.open('127.0.0.1', server.local_address.ip_port) do |client|
    peer = server.accept
    begin
      client.write('tcp request')
      ready, = IO.select([peer])
      raise 'TCP peer was not readable' unless ready == [peer]
      raise 'TCP request mismatch' unless peer.read(11) == 'tcp request'
      peer.write('tcp response')
      raise 'TCP response mismatch' unless client.read(12) == 'tcp response'
    ensure
      peer.close
    end
  end
end

raise 'localhost lookup failed' unless Addrinfo.getaddrinfo('localhost', 80, :INET, :STREAM).any?(&:ipv4_loopback?)

UDPSocket.open do |receiver|
  receiver.bind('127.0.0.1', 0)
  UDPSocket.open do |sender|
    sender.send('udp datagram', 0, '127.0.0.1', receiver.local_address.ip_port)
    copy = receiver.dup
    receiver.close
    begin
      data, address = copy.recvfrom(128)
    ensure
      copy.close
    end
    raise 'UDP datagram mismatch' unless data == 'udp datagram' && address[3] == '127.0.0.1'
  end
end

puts 'CHICAGO_SOCKET_OK'
