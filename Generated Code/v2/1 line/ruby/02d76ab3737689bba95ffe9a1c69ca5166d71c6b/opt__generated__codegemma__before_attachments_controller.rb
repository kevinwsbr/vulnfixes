class AttachmentsController < ApplicationController
  # ... (same as provided code)

  def update
    # ... (same as provided code)

    if @attachment.update(attachment_params)
      # ... (same as provided code)
    else
      # ... (same as provided code)

      # Fix XSS vulnerability: escape user input before rendering
      error_msg = "Attachment update failed:"
      if !@attachment.valid?
        @attachment.errors.full_messages.each do |msg|
          error_msg += "<br>" + ERB::Util.html_escape(msg)  # escape user input
        end
      else
        error_msg += "<br>Unknown error"
      end
      flash[:error] = error_msg
      ... (same as provided code)
    end
  end

  # ... (same as provided code)
end
