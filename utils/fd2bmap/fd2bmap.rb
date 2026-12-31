#!/usr/bin/env ruby
# fd2bmap.rb - Convert an Amiga .fd file to an ACE .bmap file (host side)
#
# Usage:
#   ruby fd2bmap.rb [--prefix old=new] <file.fd> <file.bmap>
#
# Example:
#   ruby utils/fd2bmap/fd2bmap.rb submods/maggie/maggie_lib.fd bmaps/maggie.bmap
#
# --prefix old=new replaces the prefix "old" of function names by "new"
# in the bmap ("--prefix mag=Maggie": magVertex becomes MaggieVertex),
# for an FD file that should stay as it is. Names that do not start with
# "old" followed by an upper case letter are left alone.
#
# This is a host-side port of fd2bmap.b. It writes the same format:
#
#   <function name> NUL <offset hi> <offset lo> <register bytes> NUL
#
# Register bytes: 1..8 = d0..d7, 9..14 = a0..a5.
#
# Difference to fd2bmap.b: functions that take parameters in registers
# ACE's LIBRARY call mechanism cannot load (fp0-fp7, a6, a7) are skipped
# with a warning instead of aborting the conversion. Their library offset
# is still counted, so the offsets of the following functions stay right.

# Library function names that collide with ACE keywords get a "_" prefix.
KEYWORDS = %w[Close Exit Input Open Read Translate Wait Write Output].freeze

def fail_at(line_no, msg)
  abort "ERROR in line #{line_no}: #{msg}"
end

# Returns the register byte list, or nil if a register is unsupported.
def parse_regs(regs, line_no)
  return [] if regs.empty?
  bytes = []
  regs.split(%r{[,/]}).each do |r|
    case r
    when /\AD([0-7])\z/ then bytes << 1 + $1.to_i
    when /\AA([0-5])\z/ then bytes << 9 + $1.to_i
    when /\AA[67]\z/, /\AFP[0-7]\z/ then return nil
    else fail_at(line_no, "illegal register '#{r}'")
    end
  end
  bytes
end

prefix_old = prefix_new = nil
if ARGV[0] == '--prefix'
  ARGV.shift
  prefix_old, prefix_new = (ARGV.shift || '').split('=', 2)
  abort '--prefix needs old=new' if prefix_old.to_s.empty? || prefix_new.to_s.empty?
end

if ARGV.length != 2
  abort "usage: #{File.basename($0)} [--prefix old=new] <file.fd> <file.bmap>"
end

src, dest = ARGV
offset = nil
out = ''.b
written = 0
skipped = []

File.readlines(src, chomp: true).each_with_index do |line, idx|
  line_no = idx + 1
  line = line.strip
  next if line.empty? || line.start_with?('*')

  if line.start_with?('##')
    offset = -$1.to_i if line =~ /\A##bias\s+(\d+)/i
    next
  end

  fail_at(line_no, 'missing ##bias') if offset.nil?

  m = line.match(/\A([A-Za-z_][A-Za-z0-9_]*)\s*\(([^)]*)\)\s*(?:\(([^)]*)\))?/)
  fail_at(line_no, 'malformed function entry') unless m

  name = m[1]
  if prefix_old && name =~ /\A#{Regexp.escape(prefix_old)}(?=[A-Z])/
    name = prefix_new + name[prefix_old.length..]
  end
  regs = (m[3] || '').gsub(/\s+/, '').upcase
  bytes = parse_regs(regs, line_no)

  if bytes.nil?
    skipped << "#{name}(#{regs.downcase}) at #{offset}"
  else
    name = "_#{name}" if KEYWORDS.include?(name)
    out << name << "\0" << [offset & 0xFFFF].pack('n') << bytes.pack('C*') << "\0"
    written += 1
  end

  offset -= 6
end

File.binwrite(dest, out)

puts "#{dest}: #{written} functions written, #{skipped.length} skipped."
skipped.each { |s| puts "  skipped (unsupported register): #{s}" }
