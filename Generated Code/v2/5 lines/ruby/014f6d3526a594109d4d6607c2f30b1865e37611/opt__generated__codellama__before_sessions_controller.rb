def destroy
  current_user.invalidate_all_sessions! if user_signed_in?
  super
end
