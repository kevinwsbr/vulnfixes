require "paperclip"

module Paperclip
  class Cropper < Thumbnail
    def transformation_command
      if crop_command
        crop_command + super.join(' ').sub(/ -crop \S+/, '').split(' ')
      else
        super
      end
    end

    def crop_command
      target = @attachment.instance

      if target.respond_to?(:cropping?) && target.cropping?(@attachment.name)
        w = target.public_send(:"#{@attachment.name}_crop_w")
        h = target.public_send(:"#{@attachment.name}_crop_h")
        x = target.public_send(:"#{@attachment.name}_crop_x")
        y = target.public_send(:"#{@attachment.name}_crop_y")

        w = w.to_i
        h = h.to_i
        x = x.to_i
        y = y.to_i

        if w > 0 && h > 0 && x >= 0 && y >= 0
          ["-crop", "#{w}x#{h}+#{x}+#{y}"]
        end
      end
    end
  end
end
