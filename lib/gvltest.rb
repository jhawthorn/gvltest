# frozen_string_literal: true

require_relative "gvltest/version"

begin
  require_relative "gvltest/gvltest"
rescue LoadError
  require "gvltest/gvltest"
end
