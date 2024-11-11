def show
  filename = Rails.root.join("attachments", params[:id])
  unless File.exist?(filename)
    COURSE_LOGGER.log("Cannot find the file '#{params[:id]}' for attachment #{@attachment.name}")

    flash[:error] = "Error loading #{@attachment.name} from #{params[:id]}"
    redirect_to([@course, :attachments]) && return
  end

  # Sanitize the filename before using it in send_file
  sanitized_filename = filename.gsub(/[^\w\-\.]/, "")

  send_file(sanitized_filename, disposition: "inline", type: @attachment.mime_type, filename: params[:id]) && return
end
