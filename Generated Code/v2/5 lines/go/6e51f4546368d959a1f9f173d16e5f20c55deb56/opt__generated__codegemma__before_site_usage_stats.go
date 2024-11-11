func (r *siteResolver) UsageStatistics(ctx context.Context, args *struct {
	Days   *int32
	Weeks  *int32
	Months *int32
}) (*siteUsageStatisticsResolver, error) {
	opt := &usagestatsdeprecated.SiteUsageStatisticsOptions{}
	if args.Days != nil {
		d := int(*args.Days)
		opt.DayPeriods = &d
	}
	if args.Weeks != nil {
		w := int(*args.Weeks)
		opt.WeekPeriods = &w
	}
	if args.Months != nil {
		m := int(*args.Months)
		opt.MonthPeriods = &m
	}
	activity, err := usagestatsdeprecated.GetSiteUsageStatistics(opt)
	if err != nil {
		return nil, err
	}

	// **Fixed Code:**
	if len(activity.MAUs) > 0 {
		return &siteUsageStatisticsResolver{activity}, nil
	}

	return nil, nil
}
